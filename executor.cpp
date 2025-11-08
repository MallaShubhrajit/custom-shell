#include <iostream>
#include <vector>
#include <string>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <cstring>
#include <cstdlib>
using namespace std;

void execute_command(const vector<string> &tokens, bool background) {
    vector<string> args = tokens;

    // ─────────────────────────────
    // Step 1: Split commands by '|'
    // ─────────────────────────────
    vector<vector<string>> pipelines;
    vector<string> current;
    for (auto &arg : args) {
        if (arg == "|") {
            pipelines.push_back(current);
            current.clear();
        } else {
            current.push_back(arg);
        }
    }
    pipelines.push_back(current);

    int num_pipes = pipelines.size() - 1;
    int pipefds[2 * num_pipes];

    for (int i = 0; i < num_pipes; ++i)
        pipe(pipefds + i * 2);

    for (int i = 0; i <= num_pipes; ++i) {
        pid_t pid = fork();

        if (pid == 0) {
            // Redirect input if not first command
            if (i > 0)
                dup2(pipefds[(i - 1) * 2], STDIN_FILENO);

            // Redirect output if not last command
            if (i < num_pipes)
                dup2(pipefds[i * 2 + 1], STDOUT_FILENO);

            // Close all pipe fds in child
            for (int j = 0; j < 2 * num_pipes; ++j)
                close(pipefds[j]);

            // ────────────── Step 2: Handle redirections ──────────────
            vector<string> cmd_args = pipelines[i];
            for (size_t k = 0; k < cmd_args.size(); ++k) {
                if (cmd_args[k] == ">") {
                    int fd = open(cmd_args[k + 1].c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
                    dup2(fd, STDOUT_FILENO);
                    close(fd);
                    cmd_args.erase(cmd_args.begin() + k, cmd_args.begin() + k + 2);
                    k--;
                }
                else if (cmd_args[k] == ">>") {
                    int fd = open(cmd_args[k + 1].c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
                    dup2(fd, STDOUT_FILENO);
                    close(fd);
                    cmd_args.erase(cmd_args.begin() + k, cmd_args.begin() + k + 2);
                    k--;
                }
                else if (cmd_args[k] == "<") {
                    int fd = open(cmd_args[k + 1].c_str(), O_RDONLY);
                    dup2(fd, STDIN_FILENO);
                    close(fd);
                    cmd_args.erase(cmd_args.begin() + k, cmd_args.begin() + k + 2);
                    k--;
                }
            }

            // ────────────── Step 3: Execute command ──────────────
            vector<char*> argv;
            for (auto &t : cmd_args)
                argv.push_back(const_cast<char*>(t.c_str()));
            argv.push_back(nullptr);

            execvp(argv[0], argv.data());
            perror("execvp");
            exit(1);
        }
    }

    // Close pipes in parent
    for (int j = 0; j < 2 * num_pipes; ++j)
        close(pipefds[j]);

    // Wait for children (unless background)
    if (!background) {
        for (int i = 0; i <= num_pipes; ++i)
            wait(nullptr);
    } else {
        cout << "[Background PID running]\n";
    }
}
