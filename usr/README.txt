Q1) What would be the characteristics of a program whose process would have a high nivctx number?

    A program with high nivcw (Involuntary Context Switches) is a program that uses 
    the CPU continuously without stopping to wait of input. In other words, it does
    not "give up" the CPU voluntarily and the scheduler has to interrupt it so other
    processes can run.

    So a program with high nivcw is:

        - Performing heavy computations
        - Non-blocking, which means that it does not perform sleep or wait operations
             Low in voluntary switches (nvcsw)
        - Running for long uninterrupted timeslices

Q2) What would be a program whose process would have a high nvctx number?
    
    A program with high nvctx is the opposite of the CPU-bound (nivcw) that we explaiined 
    in the previous question. A process with that characteristic could be a network server 
    waiting for requests, for example: 

    ```
    int main()
    {
        int sock = setuc_server_socket();
        while(1)
        {
            int client = accept(sock, NULL, NULL);
            handle_client(client);
        }
    }
    ```

    Let's analyze it. The programs starts a server socket and afterwardss it enters an infinite
    loop. Inside the loop, it calls `accept(sock, Null, Null)`, that waits until a client connects.
    As it waits the program does nothing so it voluntarily gives up the CPU.

Q3) What do you observe on the start time of some processes? Would you say that these are user programs, or not? Clarify your answer.

    If you look at the start time of the processes, you might see that it is very close to 0 or in other words, after the system booted.
    Only by noticing that i would think that they are kernel processes and not programms started by a user. For example, some processes 
    that started almost exactly after the system boot are, `systemd` `kthreadd`, `rcu_sched` etc. By the way, with the command `ps -eo pid,comm,lstart --sort=lstart | head`
    in a linux terminal you can she information about running processes on your system and notice that some start exactly when the system boot as 
    i already said. So, finally the proccess that start really close to the time the system boot are almost surely not user programs.