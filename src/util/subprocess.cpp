#include "util.hpp"
#include <unistd.h>
#include <sys/wait.h>
#include <sys/select.h>
#include <sys/time.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>
#include <cstring>
#include <vector>

namespace ts::util {

static void set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

static std::string read_from_fd(int fd) {
    std::string result;
    char buffer[4096];
    ssize_t count;

    while ((count = read(fd, buffer, sizeof(buffer))) > 0) {
        result.append(buffer, count);
    }

    return result;
}

Subprocess::Result Subprocess::run(const std::vector<std::string>& args,
                                    const fs::path& cwd,
                                    const std::vector<std::pair<std::string, std::string>>& env) {
    if (args.empty()) {
        return {-1, "", "No command provided"};
    }

    int stdout_pipe[2], stderr_pipe[2];
    if (pipe(stdout_pipe) != 0 || pipe(stderr_pipe) != 0) {
        return {-1, "", "Failed to create pipes"};
    }

    pid_t pid = fork();
    if (pid < 0) {
        close(stdout_pipe[0]); close(stdout_pipe[1]);
        close(stderr_pipe[0]); close(stderr_pipe[1]);
        return {-1, "", "Failed to fork"};
    }

    if (pid == 0) {
        close(stdout_pipe[0]);
        close(stderr_pipe[0]);

        dup2(stdout_pipe[1], STDOUT_FILENO);
        dup2(stderr_pipe[1], STDERR_FILENO);

        close(stdout_pipe[1]);
        close(stderr_pipe[1]);

        if (!cwd.empty()) {
            if (chdir(cwd.c_str()) != 0) {
                _exit(127);
            }
        }

        for (const auto& [key, value] : env) {
            setenv(key.c_str(), value.c_str(), 1);
        }

        std::vector<char*> argv;
        for (const auto& arg : args) {
            argv.push_back(const_cast<char*>(arg.c_str()));
        }
        argv.push_back(nullptr);

        execvp(argv[0], argv.data());
        _exit(127);
    }

    close(stdout_pipe[1]);
    close(stderr_pipe[1]);

    std::string stdout_str = read_from_fd(stdout_pipe[0]);
    std::string stderr_str = read_from_fd(stderr_pipe[0]);

    close(stdout_pipe[0]);
    close(stderr_pipe[0]);

    int status;
    waitpid(pid, &status, 0);

    int exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
    return {exit_code, stdout_str, stderr_str};
}

std::optional<Subprocess::Result> Subprocess::run_with_timeout(const std::vector<std::string>& args,
                                                                size_t timeout_us,
                                                                const fs::path& cwd) {
    if (args.empty()) {
        return std::nullopt;
    }

    int stdout_pipe[2], stderr_pipe[2];
    if (pipe(stdout_pipe) != 0 || pipe(stderr_pipe) != 0) {
        return std::nullopt;
    }

    pid_t pid = fork();
    if (pid < 0) {
        close(stdout_pipe[0]); close(stdout_pipe[1]);
        close(stderr_pipe[0]); close(stderr_pipe[1]);
        return std::nullopt;
    }

    if (pid == 0) {
        close(stdout_pipe[0]);
        close(stderr_pipe[0]);

        dup2(stdout_pipe[1], STDOUT_FILENO);
        dup2(stderr_pipe[1], STDERR_FILENO);

        close(stdout_pipe[1]);
        close(stderr_pipe[1]);

        if (!cwd.empty()) {
            if (chdir(cwd.c_str()) != 0) {
                _exit(127);
            }
        }

        std::vector<char*> argv;
        for (const auto& arg : args) {
            argv.push_back(const_cast<char*>(arg.c_str()));
        }
        argv.push_back(nullptr);

        execvp(argv[0], argv.data());
        _exit(127);
    }

    close(stdout_pipe[1]);
    close(stderr_pipe[1]);

    set_nonblocking(stdout_pipe[0]);
    set_nonblocking(stderr_pipe[0]);

    std::string stdout_str, stderr_str;
    bool timeout_occurred = false;

    struct timeval start_time;
    gettimeofday(&start_time, nullptr);

    while (true) {
        int status;
        pid_t result = waitpid(pid, &status, WNOHANG);

        if (result == pid) {
            stdout_str += read_from_fd(stdout_pipe[0]);
            stderr_str += read_from_fd(stderr_pipe[0]);
            close(stdout_pipe[0]);
            close(stderr_pipe[0]);

            int exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
            return Result{exit_code, stdout_str, stderr_str};
        }

        if (result < 0) {
            close(stdout_pipe[0]);
            close(stderr_pipe[0]);
            return std::nullopt;
        }

        struct timeval current_time;
        gettimeofday(&current_time, nullptr);

        long elapsed_us = (current_time.tv_sec - start_time.tv_sec) * 1000000 +
                         (current_time.tv_usec - start_time.tv_usec);

        if (elapsed_us >= static_cast<long>(timeout_us)) {
            timeout_occurred = true;
            break;
        }

        long remaining_us = timeout_us - elapsed_us;
        struct timeval tv;
        tv.tv_sec = remaining_us / 1000000;
        tv.tv_usec = remaining_us % 1000000;

        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(stdout_pipe[0], &readfds);
        FD_SET(stderr_pipe[0], &readfds);

        int max_fd = stdout_pipe[0] > stderr_pipe[0] ? stdout_pipe[0] : stderr_pipe[0];
        int select_result = select(max_fd + 1, &readfds, nullptr, nullptr, &tv);

        if (select_result > 0) {
            if (FD_ISSET(stdout_pipe[0], &readfds)) {
                stdout_str += read_from_fd(stdout_pipe[0]);
            }
            if (FD_ISSET(stderr_pipe[0], &readfds)) {
                stderr_str += read_from_fd(stderr_pipe[0]);
            }
        }
    }

    if (timeout_occurred) {
        kill(pid, SIGKILL);
        waitpid(pid, nullptr, 0);
    }

    close(stdout_pipe[0]);
    close(stderr_pipe[0]);

    return std::nullopt;
}

}
