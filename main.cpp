// src/main.cpp
#include <iostream>
#include <sstream>
#include <vector>
#include <string>
#include <unistd.h>
#include <sys/wait.h>
#include <cstring>
#include <cstdlib>
#include "executor.h"



using namespace std;
std::vector<std::string> history;

/* ───────────────────────────────
   Utility: Split input into tokens
   ─────────────────────────────── */
// Quote-aware tokenizer
vector<string> split(const string &s) {
    vector<string> tokens;
    string token;
    bool in_quotes = false;

    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '"') {
            in_quotes = !in_quotes;
        } 
        else if (isspace(c) && !in_quotes) {
            if (!token.empty()) {
                tokens.push_back(token);
                token.clear();
            }
        } 
        else {
            token += c;
        }
    }
    if (!token.empty()) tokens.push_back(token);
    return tokens;
}




/* ───────────────────────────────
   Built-in: Print working directory
   ─────────────────────────────── */
void print_working_dir() {
    char cwd[1024];
    if (getcwd(cwd, sizeof(cwd)) != nullptr)
        cout << cwd << endl;
    else perror("getcwd");
}

/* ───────────────────────────────
   Built-in: Clear screen
   ─────────────────────────────── */
void clear_screen() {
    cout << "\033[2J\033[H"; // ANSI escape sequence
}

/* ───────────────────────────────
   Built-in: Show environment variables
   ─────────────────────────────── */
void show_env() {
    extern char **environ;
    for (char **env = environ; *env != nullptr; ++env)
        cout << *env << endl;
}

/* ───────────────────────────────
   Built-in: Set environment variable
   ─────────────────────────────── */
void set_env(const vector<string> &tokens) {
    if (tokens.size() != 3) {
        cerr << "Usage: set VAR VALUE\n";
        return;
    }
    setenv(tokens[1].c_str(), tokens[2].c_str(), 1);
}

/* ───────────────────────────────
   Built-in: Unset environment variable
   ─────────────────────────────── */
void unset_env(const vector<string> &tokens) {
    if (tokens.size() != 2) {
        cerr << "Usage: unset VAR\n";
        return;
    }
    unsetenv(tokens[1].c_str());
}

/* ───────────────────────────────
   Built-in: Show help
   ─────────────────────────────── */
void show_help() {
    cout << "\n📘 Custom Shell Built-in Commands:\n";
    cout << "----------------------------------\n";
    cout << "exit, cd, pwd, clear, help\n";
    cout << "echo, whoami, date, mkdir, rmdir\n";
    cout << "ls, cat, cp, mv, rm, touch\n";
    cout << "env, set, unset, ps, kill, sleep\n";
    cout << "history, uptime, hostname, man\n";
    cout << "----------------------------------\n";
    cout << "Run Linux commands directly too!\n\n";
}

void change_directory(const vector<string> &tokens) {
    const char* dir = tokens.size() > 1 ? tokens[1].c_str() : getenv("HOME");
    if (chdir(dir) != 0) perror("chdir");
}


/* ───────────────────────────────
   Shell main loop
   ─────────────────────────────── */
int main() {
    string line;
while (true) {
    cout << "mysh> " << flush;
    if (!getline(cin, line)) break;
    if (line.find_first_not_of(" \t\n") == string::npos) continue;

    if (!line.empty()) {
        history.push_back(line);
    }

    size_t pos = 0;
    while ((pos = line.find('&')) != string::npos) {
        string cmd_str = line.substr(0, pos);
        auto tokens = split(cmd_str);
        if (!tokens.empty()) execute_command(tokens, true);
        line.erase(0, pos + 1);
    }

    // Trim leftover spaces before foreground execution
    line.erase(0, line.find_first_not_of(" \t"));
    if (line.empty()) continue;

    auto tokens = split(line);
    if (tokens.empty()) continue;

    string cmd = tokens[0];

    // ✅ Paste your history logic here
    if (cmd == "history") {
        for (size_t i = 0; i < history.size(); ++i)
            cout << i + 1 << "  " << history[i] << endl;
        continue;
    }

    if (cmd == "!!") {
        if (history.empty()) {
            cout << "No commands in history.\n";
            continue;
        }
        line = history.back();
        cout << line << endl;
        tokens = split(line);
        cmd = tokens[0];
    }
    else if (cmd[0] == '!' && cmd.size() > 1) {
        int index = stoi(cmd.substr(1)) - 1;
        if (index < 0 || index >= (int)history.size()) {
            cout << "No such command in history.\n";
            continue;
        }
        line = history[index];
        cout << line << endl;
        tokens = split(line);
        cmd = tokens[0];
    }

    // continue with built-in commands
    if (cmd == "exit") break;
    else if (cmd == "cd") change_directory(tokens);
    else if (cmd == "pwd") print_working_dir();
    else if (cmd == "clear") clear_screen();
    else if (cmd == "help") show_help();
    else if (cmd == "env") show_env();
    else if (cmd == "set") set_env(tokens);
    else if (cmd == "unset") unset_env(tokens);

    
    else {
    // ───── Step 1: Detect and handle pipelines ─────
    if (line.find('|') != string::npos) {
        vector<string> pipe_parts;
        stringstream ss(line);
        string segment;
        while (getline(ss, segment, '|')) {
            pipe_parts.push_back(segment);
        }

        int num_pipes = pipe_parts.size() - 1;
        int pipefds[2 * num_pipes];

        // create all pipes
        for (int i = 0; i < num_pipes; ++i)
            pipe(pipefds + i * 2);

        for (int i = 0; i <= num_pipes; ++i) {
            auto part_tokens = split(pipe_parts[i]);
            pid_t pid = fork();

            if (pid == 0) {
                // redirect input if not first command
                if (i > 0)
                    dup2(pipefds[(i - 1) * 2], 0);
                // redirect output if not last command
                if (i < num_pipes)
                    dup2(pipefds[i * 2 + 1], 1);

                // close all pipe fds in child
                for (int j = 0; j < 2 * num_pipes; ++j)
                    close(pipefds[j]);

                vector<char*> argv;
                for (auto &t : part_tokens)
                    argv.push_back(const_cast<char*>(t.c_str()));
                argv.push_back(nullptr);

                execvp(argv[0], argv.data());
                perror("execvp");
                exit(1);
            }
        }

        // close all pipe fds in parent
        for (int j = 0; j < 2 * num_pipes; ++j)
            close(pipefds[j]);

        // wait for all
        for (int i = 0; i <= num_pipes; ++i)
            wait(nullptr);
    } 
    else {
        execute_command(tokens, false);
    }
}

    }


    cout << "\nBye 👋\n";
    return 0;
}
