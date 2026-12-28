// Linux-Based Smart Task and Process Manager
// CSC322 - Operating Systems | COMSATS University Islamabad, Attock Campus
// Compile: g++ -std=c++11 smart_task_manager.cpp -o smart_task_manager -pthread

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <functional>
#include <iomanip>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <pthread.h>
#include <signal.h>

using namespace std;

// ---------- Global data ----------
struct Task {
    int id;
    string title;
    int burst;
    string status;
};

string currentUser = "";
vector<pid_t> bgPids;
pthread_mutex_t lockA = PTHREAD_MUTEX_INITIALIZER;
int doneCounter = 0;

// ---------- Small helpers ----------
string readLine(const string& msg) {
    cout << msg;
    string s;
    getline(cin, s);
    return s;
}

int readInt(const string& msg) {
    string s = readLine(msg);
    try {
        return stoi(s);
    } catch (...) {
        return -1;
    }
}

string hashPass(const string& p) {
    return to_string(hash<string>{}(p));
}

// Run a program using fork() + exec() + wait()
int runProgram(const vector<string>& args) {
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        return -1;
    }

    if (pid == 0) {
        vector<char*> a;

        for (auto& s : args)
            a.push_back((char*)s.c_str());

        a.push_back(NULL);
        execvp(a[0], a.data());

        perror("exec failed");
        _exit(1);
    }

    int status = 0;

    cout << "[Parent PID " << getpid()
         << "] created child PID " << pid << endl;

    wait(&status);

    cout << "[Parent] child " << pid
         << " finished with status "
         << WEXITSTATUS(status) << endl;

    return status;
}

// ---------- 1. USER MANAGEMENT ----------
void registerUser() {
    string u = readLine("Choose username: ");
    string p = readLine("Choose password: ");

    if (u.empty() || p.empty() ||
        u.find(' ') != string::npos) {
        cout << "Invalid input.\n";
        return;
    }

    ifstream in("data/users.txt");
    string name, h;

    while (in >> name >> h)
        if (name == u) {
            cout << "User already exists.\n";
            return;
        }

    in.close();

    ofstream out("data/users.txt", ios::app);
    out << u << " " << hashPass(p) << "\n";
    out.close();

    chmod("data/users.txt", 0600);

    cout << "Registered successfully.\n";
}

bool loginUser() {
    string u = readLine("Username: ");
    string p = readLine("Password: ");

    ifstream in("data/users.txt");
    string name, h;

    while (in >> name >> h)
        if (name == u && h == hashPass(p)) {
            currentUser = u;
            cout << "Welcome, " << u << "!\n";
            return true;
        }

    cout << "Wrong username or password.\n";
    return false;
}

// ---------- 2. TASK MANAGEMENT ----------
string taskFile() {
    return "data/tasks_" + currentUser + ".txt";
}

vector<Task> loadTasks() {
    vector<Task> v;
    ifstream in(taskFile());
    string line;

    while (getline(in, line)) {
        stringstream ss(line);
        string a, b, c, d;
        Task t;

        getline(ss, a, '|');
        getline(ss, b, '|');
        getline(ss, c, '|');
        getline(ss, d, '|');

        t.id = stoi(a);
        t.title = b;
        t.burst = stoi(c);
        t.status = d;

        v.push_back(t);
    }

    return v;
}

void saveTasks(const vector<Task>& v) {
    ofstream out(taskFile());

    for (auto& t : v)
        out << t.id << "|" << t.title << "|"
            << t.burst << "|" << t.status << "\n";

    out.close();
    chmod(taskFile().c_str(), 0600);
}

void viewTasks() {
    vector<Task> v = loadTasks();

    if (v.empty()) {
        cout << "No tasks yet.\n";
        return;
    }

    cout << left << setw(5) << "ID"
         << setw(25) << "Title"
         << setw(8) << "Burst"
         << "Status\n";

    for (auto& t : v)
        cout << setw(5) << t.id
             << setw(25) << t.title
             << setw(8) << t.burst
             << t.status << "\n";
}

void addTask() {
    vector<Task> v = loadTasks();
    Task t;

    t.id = v.empty() ? 1 : v.back().id + 1;

    t.title = readLine("Task title: ");

    t.burst = readInt("Burst time (seconds, e.g. 3): ");

    if (t.burst <= 0) {
        cout << "Invalid burst time.\n";
        return;
    }

    t.status = "Pending";

    v.push_back(t);
    saveTasks(v);

    cout << "Task added.\n";
}

void updateTask() {
    vector<Task> v = loadTasks();
    int id = readInt("Task ID to update: ");

    for (auto& t : v)
        if (t.id == id) {
            string s = readLine("New title (Enter to keep): ");

            if (!s.empty())
                t.title = s;

            s = readLine("New burst time (Enter to keep): ");

            if (!s.empty())
                t.burst = max(1, atoi(s.c_str()));

            saveTasks(v);

            cout << "Task updated.\n";
            return;
        }

    cout << "Task not found.\n";
}

void deleteTask() {
    vector<Task> v = loadTasks();

    int id = readInt("Task ID to delete: ");
    bool found = false;

    vector<Task> r;

    for (auto& t : v) {
        if (t.id == id)
            found = true;
        else
            r.push_back(t);
    }

    saveTasks(r);

    cout << (found ? "Task deleted.\n" : "Task not found.\n");
}

void markTask() {
    vector<Task> v = loadTasks();
    int id = readInt("Task ID: ");

    for (auto& t : v)
        if (t.id == id) {
            t.status = (t.status == "Pending")
                       ? "Completed" : "Pending";

            saveTasks(v);

            cout << "Task is now " << t.status << ".\n";
            return;
        }

    cout << "Task not found.\n";
}

void taskMenu() {
    while (true) {
        cout << "\n--- TASK MANAGEMENT ---\n"
             "1.Add 2.View 3.Update 4.Delete "
             "5.Mark Completed/Pending 0.Back\n";

        int c = readInt("Choice: ");

        if (c == 1)
            addTask();
        else if (c == 2)
            viewTasks();
        else if (c == 3)
            updateTask();
        else if (c == 4)
            deleteTask();
        else if (c == 5)
            markTask();
        else if (c == 0)
            return;
    }
}

// ---------- 3. PROCESS MANAGEMENT ----------
void processMenu() {
    while (true) {
        cout << "\n--- PROCESS MANAGEMENT ---\n"
             "1.List my processes 2.Run a program (fork+exec+wait)\n"
             "3.Run a task as background process "
             "4.Show my background processes\n"
             "5.Terminate a process (kill) "
             "6.Wait for all background processes 0.Back\n";

        int c = readInt("Choice: ");

        if (c == 1) {
            runProgram({
                "ps", "-u",
                currentUser == "" ? "root" :
                getenv("USER") ? getenv("USER") : "root",
                "-o", "pid,ppid,stat,comm"
            });

        } else if (c == 2) {
            string cmd = readLine(
                "Program to run (e.g. ls, date, whoami): "
            );

            runProgram({cmd});

        } else if (c == 3) {
            vector<Task> v = loadTasks();
            int id = readInt("Task ID to run: ");

            for (auto& t : v)
                if (t.id == id) {
                    pid_t pid = fork();

                    if (pid == 0) {
                        cout << " [Task '" << t.title
                             << "' started, PID "
                             << getpid() << "]" << endl;

                        sleep(t.burst);

                        cout << " [Task '" << t.title
                             << "' finished]" << endl;

                        _exit(0);
                    }

                    bgPids.push_back(pid);

                    cout << "Task running in background with PID "
                         << pid << endl;
                }

        } else if (c == 4) {
            for (pid_t p : bgPids) {
                int st;

                pid_t r = waitpid(p, &st, WNOHANG);

                cout << "PID " << p
                     << (r == 0 ? " : running\n" : " : finished\n");
            }

            if (bgPids.empty())
                cout << "No background processes.\n";

        } else if (c == 5) {
            int p = readInt("PID to terminate: ");

            if (kill(p, SIGTERM) == 0) {
                waitpid(p, NULL, 0);
                cout << "Process " << p << " terminated.\n";
            } else {
                perror("kill");
            }

        } else if (c == 6) {
            for (pid_t p : bgPids)
                waitpid(p, NULL, 0);

            bgPids.clear();

            cout << "All background processes finished.\n";

        } else if (c == 0) {
            return;
        }
    }
}

// ---------- 4. CPU SCHEDULING ----------
struct Proc {
    string name;
    int burst, wt, tat;
};

void printResult(vector<Proc>& p) {
    double sw = 0, st = 0;

    cout << left << setw(22) << "Task"
         << setw(8) << "Burst"
         << setw(10) << "Waiting"
         << "Turnaround\n";

    for (auto& x : p) {
        cout << setw(22) << x.name
             << setw(8) << x.burst
             << setw(10) << x.wt
             << x.tat << "\n";

        sw += x.wt;
        st += x.tat;
    }

    cout << fixed << setprecision(2)
         << "Average waiting time    = "
         << sw / p.size() << "\n"
         << "Average turnaround time = "
         << st / p.size() << "\n";
}

void fcfs(vector<Proc> p) {
    int time = 0;

    for (auto& x : p) {
        x.wt = time;
        time += x.burst;
        x.tat = time;
    }

    cout << "\n== FCFS ==\n";
    printResult(p);
}

void sjf(vector<Proc> p) {
    sort(p.begin(), p.end(),
         [](const Proc& a, const Proc& b) {
             return a.burst < b.burst;
         });

    int time = 0;

    for (auto& x : p) {
        x.wt = time;
        time += x.burst;
        x.tat = time;
    }

    cout << "\n== SJF ==\n";
    printResult(p);
}

void roundRobin(vector<Proc> p, int q) {
    int n = p.size(), time = 0, done = 0;
    vector<int> rem(n);

    for (int i = 0; i < n; i++)
        rem[i] = p[i].burst;

    while (done < n)
        for (int i = 0; i < n; i++) {
            if (rem[i] == 0)
                continue;

            int run = min(q, rem[i]);

            time += run;
            rem[i] -= run;

            if (rem[i] == 0) {
                p[i].tat = time;
                p[i].wt = time - p[i].burst;
                done++;
            }
        }

    cout << "\n== Round Robin (quantum "
         << q << ") ==\n";

    printResult(p);
}

void schedulingMenu() {
    vector<Task> v = loadTasks();
    vector<Proc> p;

    for (auto& t : v)
        if (t.status == "Pending")
            p.push_back({t.title, t.burst, 0, 0});

    if (p.empty()) {
        cout << "No pending tasks to schedule.\n";
        return;
    }

    int q = readInt(
        "Time quantum for Round Robin (e.g. 2): "
    );

    if (q <= 0)
        q = 2;

    fcfs(p);
    sjf(p);
    roundRobin(p, q);
}

// ---------- 5. MULTITHREADING ----------
struct ThreadArg {
    string title;
    int burst;
};

void* taskThread(void* arg) {
    ThreadArg* a = (ThreadArg*)arg;

    cout << " Thread started for task: "
         << a->title << endl;

    sleep(a->burst);

    pthread_mutex_lock(&lockA);

    doneCounter++;

    ofstream log("data/log.txt", ios::app);

    log << currentUser << " finished task "
        << a->title << "\n";

    cout << " Task finished: " << a->title
         << " (total finished = "
         << doneCounter << ")" << endl;

    pthread_mutex_unlock(&lockA);

    return NULL;
}

volatile long counterNoLock = 0, counterLock = 0;

void* addNoLock(void*) {
    for (int i = 0; i < 3000000; i++)
        counterNoLock = counterNoLock + 1;

    return NULL;
}

void* addWithLock(void*) {
    for (int i = 0; i < 3000000; i++) {
        pthread_mutex_lock(&lockA);

        counterLock = counterLock + 1;

        pthread_mutex_unlock(&lockA);
    }

    return NULL;
}

void threadMenu() {
    while (true) {
        cout << "\n--- MULTITHREADING ---\n"
             "1.Run all pending tasks concurrently (threads+mutex)\n"
             "2.Race-condition demo (without and with mutex) 0.Back\n";

        int c = readInt("Choice: ");

        if (c == 1) {
            vector<Task> v = loadTasks();
            vector<ThreadArg> args;
            vector<int> idx;

            for (size_t i = 0; i < v.size(); i++)
                if (v[i].status == "Pending") {
                    args.push_back({v[i].title, v[i].burst});
                    idx.push_back(i);
                }

            if (args.empty()) {
                cout << "No pending tasks.\n";
                continue;
            }

            vector<pthread_t> th(args.size());

            doneCounter = 0;

            for (size_t i = 0; i < args.size(); i++)
                pthread_create(
                    &th[i], NULL, taskThread, &args[i]
                );

            for (size_t i = 0; i < args.size(); i++)
                pthread_join(th[i], NULL);

            for (int i : idx)
                v[i].status = "Completed";

            saveTasks(v);

            cout << "All tasks completed using threads.\n";

        } else if (c == 2) {
            pthread_t t1, t2, t3;

            counterNoLock = 0;
            counterLock = 0;

            pthread_create(&t1, NULL, addNoLock, NULL);
            pthread_create(&t2, NULL, addNoLock, NULL);
            pthread_create(&t3, NULL, addNoLock, NULL);

            pthread_join(t1, NULL);
            pthread_join(t2, NULL);
            pthread_join(t3, NULL);

            cout << "WITHOUT mutex: expected 9000000, got "
                 << counterNoLock << "\n";

            pthread_create(&t1, NULL, addWithLock, NULL);
            pthread_create(&t2, NULL, addWithLock, NULL);
            pthread_create(&t3, NULL, addWithLock, NULL);

            pthread_join(t1, NULL);
            pthread_join(t2, NULL);
            pthread_join(t3, NULL);

            cout << "WITH mutex   : expected 9000000, got "
                 << counterLock << "\n";

        } else if (c == 0) {
            return;
        }
    }
}

// ---------- 6. FILE MANAGEMENT ----------
void fileMenu() {
    while (true) {
        cout << "\n--- FILE MANAGEMENT ---\n"
             "1.Create directory 2.Create/write file 3.Read file\n"
             "4.Search file by name 5.Change permissions "
             "6.Show permissions 0.Back\n";

        int c = readInt("Choice: ");

        if (c == 1) {
            string d = readLine("Directory name: ");

            cout << (mkdir(d.c_str(), 0755) == 0
                     ? "Directory created.\n"
                     : "Could not create directory.\n");

        } else if (c == 2) {
            string f = readLine("File name: ");
            string text = readLine("Text to write: ");

            ofstream out(f, ios::app);
            out << text << "\n";

            cout << "Saved to " << f << "\n";

        } else if (c == 3) {
            string f = readLine("File name: ");

            ifstream in(f);
            string line;

            if (!in)
                cout << "File not found.\n";

            while (getline(in, line))
                cout << line << "\n";

        } else if (c == 4) {
            string n = readLine(
                "Name to search (e.g. tasks_*): "
            );

            runProgram({"find", ".", "-name", n});

        } else if (c == 5) {
            string f = readLine("File name: ");

            string m = readLine(
                "New mode in octal (e.g. 600, 644, 755): "
            );

            if (chmod(
                f.c_str(),
                strtol(m.c_str(), NULL, 8)
            ) == 0)
                cout << "Permissions changed.\n";
            else
                perror("chmod");

        } else if (c == 6) {
            string f = readLine("File name: ");

            runProgram({"ls", "-l", f});

        } else if (c == 0) {
            return;
        }
    }
}

// ---------- 7. MEMORY MANAGEMENT ----------
void allocate(
    vector<int> blocks,
    const vector<int>& procs,
    const string& method
) {
    cout << "\n== " << method << " ==\n";

    for (size_t i = 0; i < procs.size(); i++) {
        int pick = -1;

        for (size_t j = 0; j < blocks.size(); j++) {
            if (blocks[j] < procs[i])
                continue;

            if (method == "First Fit") {
                pick = j;
                break;
            }

            if (method == "Best Fit" &&
                (pick == -1 || blocks[j] < blocks[pick]))
                pick = j;

            if (method == "Worst Fit" &&
                (pick == -1 || blocks[j] > blocks[pick]))
                pick = j;
        }

        cout << "Process " << i + 1
             << " (" << procs[i] << " KB) -> ";

        if (pick == -1) {
            cout << "NOT ALLOCATED\n";
        } else {
            cout << "Block " << pick + 1 << "\n";
            blocks[pick] -= procs[i];
        }
    }

    cout << "Remaining block sizes: ";

    for (int b : blocks)
        cout << b << " ";

    cout << "\n";
}

void memoryMenu() {
    vector<int> blocks, procs;

    string a = readLine(
        "Memory block sizes in KB, separated by spaces "
        "(Enter = sample 100 500 200 300 600): "
    );

    string b = readLine(
        "Process sizes in KB, separated by spaces "
        "(Enter = sample 212 417 112 426): "
    );

    if (a.empty())
        a = "100 500 200 300 600";

    if (b.empty())
        b = "212 417 112 426";

    stringstream s1(a), s2(b);
    int x;

    while (s1 >> x)
        blocks.push_back(x);

    while (s2 >> x)
        procs.push_back(x);

    allocate(blocks, procs, "First Fit");
    allocate(blocks, procs, "Best Fit");
    allocate(blocks, procs, "Worst Fit");
}

// ---------- MAIN ----------
int main() {
    mkdir("data", 0700);

    while (true) {
        cout << "\n===== SMART TASK AND PROCESS MANAGER =====\n";

        if (currentUser.empty()) {
            cout << "1.Register 2.Login 0.Exit\n";

            int c = readInt("Choice: ");

            if (c == 1)
                registerUser();
            else if (c == 2)
                loginUser();
            else if (c == 0)
                break;

        } else {
            cout << "Logged in as: " << currentUser
                 << "\n1.Tasks 2.Processes 3.CPU Scheduling "
                 << "4.Multithreading 5.Files 6.Memory "
                 << "7.Logout 0.Exit\n";

            int c = readInt("Choice: ");

            if (c == 1)
                taskMenu();
            else if (c == 2)
                processMenu();
            else if (c == 3)
                schedulingMenu();
            else if (c == 4)
                threadMenu();
            else if (c == 5)
                fileMenu();
            else if (c == 6)
                memoryMenu();
            else if (c == 7) {
                currentUser = "";
                cout << "Logged out.\n";
            }
            else if (c == 0)
                break;
        }

        if (cin.eof())
            break;
    }

    cout << "Goodbye!\n";

    return 0;
}
