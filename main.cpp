#include "FIFO.h"
#include "LRU.h"
#include "LFU.h"
#include "Clock.h"

#include <iostream>
#include <unistd.h>
#include <sys/ptrace.h>
#include <string>
#include <cstdlib>
#include <sys/wait.h>
#include <sys/errno.h>
#include <sys/user.h>
#include <getopt.h>
#include <linux/ptrace.h>
#include <memory>

int main(int argc, char* argv[]) {

    //Four variables that can be changed via command line
    std::string replace_policy;
    int max_pages = 10;
    bool verbose = false;
    bool quiet = false;

    int option;

    //Using getopt to help parse command line arguments
    while ((option = getopt(argc, argv, "+p:n:vq")) != -1) {

	switch (option) {

	
	    case 'p':
		replace_policy = optarg;
		break;


	    case 'n':
		max_pages = std::atoi(optarg);
		break;


            case 'v':
                verbose = true;
                break;


	    case 'q':
		quiet = true;
		break;


	    default:
		std::cerr << "Invalid command line option. Usage: -p (mode) - n (int) -v -q" << std::endl;
		return 1;
	}
    }

    // Enforces an acceptable number of pages
    if (max_pages <= 0) {
	std::cerr << "Maximum pages must be greater than zero!!!" << std::endl;
	return 1;
    }

    if (optind >= argc) {
	std::cerr << "No program was specified to trace!!" << std::endl;
	return 1;
    }


    // PageReplacement policies
    std::unique_ptr<PageReplacement> policy;

    if (replace_policy == "fifo") {
	policy.reset(new FIFO(max_pages));
    }
    else if (replace_policy == "lru") {
	policy.reset(new LRU(max_pages));
    }
    else if (replace_policy == "lfu") {
	policy.reset(new LFU(max_pages));
    }
    else if (replace_policy == "clock") {
	policy.reset(new Clock(max_pages));
    }
    else {
	std::cerr << "Invalid or missing replacement policy! " 
		  << "The policies are: fifo, lfu, lru, clock (all lowercase!)" << std::endl;

	return 1;
    }

    unsigned long memory_references = 0;
    unsigned long page_faults = 0;
    
    // Child process
    pid_t ch_pid = fork();
    if (ch_pid == 0) {
        // Tell parent to trace this process
        ptrace(static_cast<__ptrace_request>(PTRACE_TRACEME), getpid(), nullptr, nullptr);
        raise(SIGSTOP); // stop myself so the parent can start tracing

	execvp(argv[optind], &argv[optind]);

	//Only reachable if the execvp fails
	perror("execvp failed :(");
	return 1;


    // Parent process
    } else {
        struct user_regs_struct regs;

        // Wait for the child to stop before starting to trace
	int status;
        waitpid(ch_pid, &status, 0);

	long page_size = sysconf(_SC_PAGESIZE);
        perror("After first wait in parent");
        ptrace((__ptrace_request) PTRACE_SETOPTIONS, ch_pid, nullptr, PTRACE_O_TRACESYSGOOD);
        perror("After PTRACE_SETOPTIONS");

        // Start tracing at the (first) system call of the child process
        ptrace((__ptrace_request) PTRACE_SINGLESTEP, ch_pid, nullptr, nullptr);
        perror("After PTRACE_SYSCALL");

        while(true) {
            pid_t who = waitpid(ch_pid, &status, 0);

	    if (who == -1) {
	    perror("waitpid failed");
	    break;
	    }

	    //Checks wether the child has finished
	    if (WIFEXITED(status) || WIFSIGNALED(status)) {
	        break;	    
	    }

	    // Begin inspection once the child has stopped
	    if (WIFSTOPPED(status)) {

		

	    // Get information about the current CPU register
	    ptrace((__ptrace_request) PTRACE_GETREGS, ch_pid, nullptr, &regs);
	    unsigned long page_num = regs.rip / page_size;

	    memory_references++;

	    if (policy->access(page_num)) {
		page_faults++;
	    }

	    // Variables and conditions used by the output options like verbose and quiet

	    static unsigned long previous_page = 0;
	    static bool first_reference = true;

	    if (!quiet) {
	    
		if (verbose || first_reference || page_num != previous_page) {

		    std::cout << "[" << std::dec << memory_references << "/" << page_faults
			      << "] At: " << std::hex << regs.rip;

		    if (first_reference || page_num != previous_page) {
			std::cout << " Page: " << page_num;
		    }

		    std::cout << std::endl;
		}
	    }

	    previous_page = page_num;
	    first_reference = false;

            // Continue tracing through individual instructions of the child process
	    ptrace((__ptrace_request) PTRACE_SINGLESTEP, ch_pid, nullptr, nullptr);

            }
	}

	// Outside the while loop
	if (quiet) {
	    std::cout << "Total memory references: " << memory_references << std::endl;
	    std::cout << "Total page faults: " << page_faults << std::endl;
	}
    }
    return 0;
}

