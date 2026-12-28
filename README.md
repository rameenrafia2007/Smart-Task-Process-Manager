# Linux-Based Smart Task and Process Manager

A menu-based Operating Systems (CSC322) semester lab project written in C++ on Ubuntu Linux. It combines personal task management with core OS concepts and POSIX system calls.

## Modules
1. User Management (registerUser, loginUser, chmod 0600)
2. Task Management (Add, View, Update, Delete, Mark Completed/Pending)
3. Process Management (fork, execvp, wait, waitpid, kill)
4. CPU Scheduling (FCFS, SJF, Round Robin)
5. Multithreading (pthread_create, pthread_join, pthread_mutex_lock)
6. File Management (mkdir, file I/O, find, chmod, ls -l)
7. Memory Management (First Fit, Best Fit, Worst Fit)

## Compile & Run (Ubuntu)
    g++ -std=c++11 smart_task_manager.cpp -o smart_task_manager -pthread
    ./smart_task_manager

## Contributors
- Maryam Yaseen (FA24-BSE-006)
- Tehreem Fatima (FA24-BSE-012)
- Areesha Imran (FA24-BSE-015)
- Mahnoor Hassan (FA24-BSE-036)
- Rafia Rameen (FA24-BSE-051)
- Samrina Manahil (FA24-BSE-052)
