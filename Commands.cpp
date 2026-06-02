#include <unistd.h>
#include <string.h>
#include <iostream>
#include <vector>
#include <sstream>
#include <sys/wait.h>
#include <iomanip>
#include "Commands.h"

#include <climits>
#include <regex>
#include <fcntl.h>
#include <sys/utsname.h>
#include <time.h>
#include <sys/stat.h>
#include <pwd.h>
#include <ftw.h>
#include <dirent.h>
#include <syscall.h>

using namespace std;

const std::string WHITESPACE = " \n\r\t\f\v";

const std::vector<std::string> RESERVED = {"chprompt", "showpid", "pwd", "cd", "jobs",
"fg", "quit", "kill", "alias", "unalias", "unsetenv", "sysinfo"};

#define BUFFER_SIZE 1024
#define LARGER_BUFFER_SIZE 4096
extern char** __environ;



struct UsbDevice {
    int devnum_val;
    std::string devnum;
    std::string vendor;
    std::string product;
    std::string manufacturer;
    std::string product_name;
    std::string power;
};

std::string readSysfsAttribute(const std::string& path) {
    int fd = open(path.c_str(), O_RDONLY);
    if (fd == -1) {
        perror("smash error: open failed");
        return "N/A";
    }

    char buf[256];
    ssize_t nread;
    if ((nread = read(fd, buf, sizeof(buf) - 1)) == -1) {
        perror("smash error: read failed");
    }
    close(fd);

    if (nread <= 0) {
        return "N/A";
    }
    buf[nread] = '\0';

    std::string s(buf);
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) {
        s.pop_back();
    }
    while (!s.empty() && s.front() == ' ') {
        s.erase(0, 1);
    }

    return s.empty() ? "N/A" : s;
}



#if 0
#define FUNC_ENTRY()  \
  cout << __PRETTY_FUNCTION__ << " --> " << endl;

#define FUNC_EXIT()  \
  cout << __PRETTY_FUNCTION__ << " <-- " << endl;
#else
#define FUNC_ENTRY()
#define FUNC_EXIT()
#endif

string _ltrim(const std::string &s) {
    size_t start = s.find_first_not_of(WHITESPACE);
    return (start == std::string::npos) ? "" : s.substr(start);
}

string _rtrim(const std::string &s) {
    size_t end = s.find_last_not_of(WHITESPACE);
    return (end == std::string::npos) ? "" : s.substr(0, end + 1);
}

string _trim(const std::string &s) {
    return _rtrim(_ltrim(s));
}

int _parseCommandLine(const char *cmd_line, char **args) {
    FUNC_ENTRY()
    int i = 0;
    std::istringstream iss(_trim(string(cmd_line)).c_str());
    for (std::string s; iss >> s;) {
        args[i] = (char *) malloc(s.length() + 1);
        memset(args[i], 0, s.length() + 1);
        strcpy(args[i], s.c_str());
        args[++i] = NULL;
    }
    return i;
    FUNC_EXIT()
}

bool _isBackgroundCommand(const char *cmd_line) {
    const string str(cmd_line);
    return str[str.find_last_not_of(WHITESPACE)] == '&';
}

void _removeBackgroundSign(char *cmd_line) {
    const string str(cmd_line);
    // find last character other than spaces
    unsigned int idx = str.find_last_not_of(WHITESPACE);
    // if all characters are spaces then return
    if (idx == string::npos) {
        return;
    }
    // if the command line does not end with & then return
    if (cmd_line[idx] != '&') {
        return;
    }
    // replace the & (background sign) with space and then remove all tailing spaces.
    cmd_line[idx] = ' ';
    // truncate the command line string up to the last non-space character
    cmd_line[str.find_last_not_of(WHITESPACE, idx) + 1] = 0;
}

// TODO: Add your implementation for classes in Commands.h
Command::Command(const char *cmd_line) {
    strcpy(raw, cmd_line);
    strcpy(clean, cmd_line);
    if (_isBackgroundCommand(clean)) {
        _removeBackgroundSign(clean);
    }
    argc = _parseCommandLine(_trim(string(cmd_line)).c_str(), argv);
}
Command::~Command() {
    for (int i = 0; i < argc; i++) {
        delete argv[i];
    }
}

BuiltInCommand::BuiltInCommand(const char *cmd_line) : Command(cmd_line) {
}

ChPromptCommand::ChPromptCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {
}

ShowPidCommand::ShowPidCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {
}

GetCurrDirCommand::GetCurrDirCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {
}

ChangeDirCommand::ChangeDirCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {
}

JobsCommand::JobsCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {
}

ForegroundCommand::ForegroundCommand(const char* cmd_line) : BuiltInCommand(cmd_line) {
}

QuitCommand::QuitCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {
}

KillCommand::KillCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {
}

AliasCommand::AliasCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {
}

UnAliasCommand::UnAliasCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {
}

UnSetEnvCommand::UnSetEnvCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {
}

SysInfoCommand::SysInfoCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {
}

ExternalCommand::ExternalCommand(const char *cmd_line, bool background)
    : Command(cmd_line), background(background) {
}

DiskUsageCommand::DiskUsageCommand(const char *cmd_line) : Command(cmd_line) {
}

WhoAmICommand::WhoAmICommand(const char *cmd_line) : Command(cmd_line) {
}

RedirectionCommand::RedirectionCommand(const char *cmd_line, bool append)
    : Command(cmd_line), to_append(append) {
}

PipeCommand::PipeCommand(const char *cmd_line, bool redirct)
    : Command(cmd_line), stderr_redirct(redirct) {
}

USBInfoCommand::USBInfoCommand(const char *cmd_line) : Command(cmd_line) {
}








void ShowPidCommand::execute() {
    std::cout << "smash pid is " << getpid() << std::endl;
}

void GetCurrDirCommand::execute() {
    char buf[PATH_MAX];
    if (getcwd(buf, PATH_MAX) == NULL) {
        perror("smash error: getcwd failed");
    }
    std::cout << buf << std::endl;
}

void ChPromptCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();

    if (argc == 1) {
        smash.chPrompt(std::string("smash"));
    }
    else {
        smash.chPrompt(std::string(argv[1]));
    }
}

void ChangeDirCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();

    char* currPwd = new char[PATH_MAX];
    getcwd(currPwd, PATH_MAX);

    if (argc == 1) {
        return;
    }
    if (argc > 2) {
        std::cerr << "smash error: cd: too many arguments" << std::endl;
    }
    else if (string(argv[1]) == "-") {
        if (smash.getLastPwd() == nullptr) {
            std::cerr << "smash error: cd: OLDPWD not set" << std::endl;
        }
        else {
            if (chdir(smash.getLastPwd()) == 0) {
                delete smash.getLastPwd();
                smash.chLastPwd(currPwd);
            }
            else {
                perror("smash error: chdir failed");
            }
        }
    }
    else {
        if (chdir(argv[1]) == 0) {
            delete smash.getLastPwd();
            smash.chLastPwd(currPwd);
        }
        else {
            perror("smash error: chdir failed");
        }
    }
}

void JobsCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();
    smash.jobs->printJobsList();
}

void ForegroundCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();

    std::regex pattern(R"(fg(?:\s+([0-9]+))?$)");
    std::smatch matches;
    std::string str = clean;

    if (!std::regex_match(str, matches, pattern)) {
        std::cerr << "smash error: fg: invalid arguments" << std::endl;
    }
    else {
        if (matches[1].matched) {
            JobEntry* job = smash.jobs->getJobById(stoi(matches[1]));
            if (job == nullptr) {
                std::cerr << "smash error: fg: job-id " << matches[1] << " does not exist" << std::endl;
            }
            else {
                std::cout << job->getCmdLine() << " " << job->getPid() << std::endl;
                int status;
                if (waitpid(job->getPid(), &status, 0) == -1) {
                    perror("smash error: waitpid failed");
                }
                smash.jobs->removeJobById(stoi(matches[1]));
            }
        }
        else if (smash.jobs->isEmpty()) {
            std::cerr << "smash error: fg: jobs list is empty" << std::endl;
        }
        else {
            JobEntry* job = smash.jobs->getLastJob();
            std::cout << job->getCmdLine() << " " << job->getPid() << std::endl;
            int status;
            if (waitpid(job->getPid(), &status, 0) == -1) {
                perror("smash error: waitpid failed");
            }
        }
    }
}

void QuitCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();

    if (argc > 1 && string(argv[1]) == "kill") {
        std::cout << smash.getPrompt() << ": sending SIGKILL signal to " << smash.jobs->countJobs() << " jobs:" << std::endl;
        smash.jobs->killAllJobs();
    }
    exit(0);
}

void KillCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();

    std::regex pattern(R"(kill\s+(-[0-9]+)\s+([0-9]+)$)");
    std::smatch matches;
    std::string str = clean;

    if (!std::regex_match(str, matches, pattern)) {
        std::cerr << "smash error: kill: invalid arguments" << std::endl;
    }
    else {
        JobEntry* job = smash.jobs->getJobById(stoi(matches[2]));
        if (job == nullptr) {
            std::cerr << "smash error: kill: job-id " << matches[2] << " does not exist" << std::endl;
        }
        else {
            std::cout << "signal number " << matches[1] << " was sent to pid " << job->getPid() << std::endl;
            if (kill(job->getPid(), stoi(matches[1])) == -1) {
                perror("smash error: kill failed");
            }
            smash.jobs->removeJobById(job->getId());
        }
    }
}

void AliasCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();

    if (argc == 1) {
        smash.printAliases();
    }
    else {
        std::regex pattern(R"(alias ([a-zA-Z0-9_]+)='([^']*)'$)");
        std::smatch matches;
        std::string str = clean;

        if (!std::regex_match(str, matches, pattern)) {
            std::cerr << "smash error: alias: invalid alias format" << std::endl;
        }
        else if (smash.checkAliasExist(matches[1]) ||
            std::find(RESERVED.begin(), RESERVED.end(), matches[1]) != RESERVED.end()) {
            std::cerr << "smash error: alias: " << matches[1] << " already exists or is a reserved command" << std::endl;
        }
        else {
            smash.addAlias(matches[1], matches[2]);
        }
    }
}

void UnAliasCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();

    if (argc == 1) {
        std::cerr << "smash error: unalias: not enough arguments" << std::endl;
    }
    else {
        for (int i = 1; i < argc; i++) {
            if (!smash.checkAliasExist(argv[i])) {
                std::cerr << "smash error: unalias: " << argv[i] << " alias does not exist" << std::endl;
            }
            else {
                smash.removeAlias(argv[i]);
            }
        }
    }
}

void UnSetEnvCommand::execute() {
    if (argc == 1) {
        std::cerr << "smash error: unsetenv: not enough arguments" << std::endl;
    }
    else {
        // opening environ file
        int pid = getpid();
        std::string path = "/proc/" + to_string(pid) + "/environ";
        int fd = open(path.c_str(), O_RDONLY);
        if (fd == -1) {
            perror("smash error: open failed");
        }

        // reading file
        std::string contents;
        char buf[BUFFER_SIZE];
        ssize_t bytes_read;
        while ((bytes_read = read(fd, buf, BUFFER_SIZE)) > 0) {
            contents.append(buf, bytes_read);
        }
        if (bytes_read == -1) {
            perror("smash error: read failed");
        }

        // looking for the variables
        for (int i = 1; i < argc; i++) {
            std::string target = string(argv[i]) + "=";
            if (contents.find(target) != std::string::npos) {
                // finding and deleting the env variable
                for (int j = 0; __environ[j] != nullptr; j++) {
                    std::string curr_entry(__environ[j]);

                    if (curr_entry.find(target) != std::string::npos) {
                        for (int k = j; __environ[k] != nullptr; ++k) {
                            __environ[k] = __environ[k + 1];
                        }
                        break;
                    }
                }
            }
            else {
                std::cerr << "smash error: unsetenv: " << argv[i] << " does not exist" << std::endl;
                break;
            }
        }

        close(fd);
    }
}

// Missing the number of seconds by 1, calculating rounding wrong?
void SysInfoCommand::execute() {
    struct utsname buf;
    if (uname(&buf) == -1) {
        perror("smash error: uname failed");
    }

    time_t boot_time;
    int fd = open("/proc/stat", O_RDONLY);

    char fd_buf[4096];
    ssize_t bytes_read = read(fd, fd_buf, sizeof(fd_buf) - 1);
    close(fd);
    fd_buf[bytes_read] = '\0';

    char* btime_ptr = strstr(fd_buf, "btime");
    if (btime_ptr != nullptr) {
        long long boot_epoch = 0;
        if (sscanf(btime_ptr, "btime %lld", &boot_epoch) == 1) {
            boot_time = (time_t)boot_epoch;
        }
    }
    std::tm* boot_time_print = std::localtime(&boot_time);

    std::cout << "System: " << buf.sysname << std::endl;
    std::cout << "Hostname: " << buf.nodename << std::endl;
    std::cout << "Kernel: " << buf.release << std::endl;
    std::cout << "Architecture: " << buf.machine << std::endl;
    std::cout << "Boot Time: " << std::put_time(boot_time_print, "%Y-%m-%d %H:%M:%S") << std::endl;
}

void ExternalCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();
    bool complex_flag = false;

    // checking if command is complex
    if (string(clean).find_first_of("*?") != std::string::npos) {
        complex_flag = true;
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("smash error: fork failed");
    }

    // running the child
    else if (pid == 0) {
        setpgrp();
        if (complex_flag == false) {
            if (execvp(argv[0], argv) == -1) {
                perror("smash error: execvp failed");
                exit(1);
            }
        }
        else {
            // making a new bash command
            char* new_args[4];
            new_args[0] = (char*)("/bin/bash");
            new_args[1] = (char*)("-c");
            new_args[2] = clean;
            new_args[3] = nullptr;
            if (execv(new_args[0], new_args) == -1) {
                perror("smash error: execv failed");
                exit(1);
            }
        }
    }

    // handling both background and foreground on parent
    else {
        if (background) {
            smash.jobs->addJob(this, pid);
        }
        else {
            smash.setForegroundPid(pid);

            int status;
            if (waitpid(pid, &status, 0) == -1) {
                perror("smash error: waitpid failed");
            }

            smash.setForegroundPid(0);
        }
    }
}

static long long global_total_bytes = 0;

int du_callback(const char* fpath, const struct stat* stat_buf, int tflag, struct FTW* ftw_buf) {
    global_total_bytes += stat_buf->st_size;
    return 0;
}

void DiskUsageCommand::execute() {
    std::string path;

    if (argc == 1) {
        path = ".";
    }
    else if (argc == 2) {
        path = argv[1];
    }
    else {
        std::cerr << "smash error: du: too many arguments" << std::endl;
        return;
    }

    global_total_bytes = 0;
    if (nftw(path.c_str(), du_callback, 20, FTW_PHYS) == -1) {
        perror("smash error: nftw failed");
        return;
    }

    long long total_kb = (global_total_bytes + 1023) / 1024;
    std::cout << "Total disk usage: " << total_kb << " KB" << std::endl;
}


void WhoAmICommand::execute() {
    uid_t uid = getuid();
    gid_t gid = getgid();

    struct passwd* pw = getpwuid(uid);
    if (pw == nullptr) {
        perror("smash error: getpwuid failed");
        return;
    }

    std::cout << pw->pw_name << std::endl;
    std::cout << uid << std::endl;
    std::cout << gid << std::endl;
    std::cout << pw->pw_dir << std::endl;
}

void RedirectionCommand::execute() {
    std::string cmd_s = _trim(std::string(clean));
    std::string seperator = to_append ? ">>" : ">";

    size_t seperator_pos = cmd_s.find(seperator);

    std::string left_cmd = _trim(cmd_s.substr(0, seperator_pos));
    std::string file_path = _trim(cmd_s.substr(seperator_pos + seperator.length()));

    if (!file_path.empty() && file_path.back() == '&') {
        file_path.pop_back();
        file_path = _trim(file_path);
    }

    // saving original terminal to restore later
    int screen_fd = dup(1);
    if (screen_fd == -1) {
        perror("smash error: dup failed");
        return;
    }

    int file_fd;
    if (to_append) {
        file_fd = open(file_path.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0666);
    }
    else {
        file_fd = open(file_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
    }

    if (file_fd == -1) {
        perror("smash error: open failed");
        close(screen_fd);
        return;
    }

    // changing stdout to file
    if (dup2(file_fd, 1) == -1) {
        perror("smash error: dup2 failed");
        close(file_fd);
        close(screen_fd);
        return;
    }
    close(file_fd);

    Command* command_to_redirect = SmallShell::getInstance().CreateCommand(left_cmd.c_str());
    if (command_to_redirect != nullptr) {
        command_to_redirect->execute();
        delete command_to_redirect;
    }

    // changing back to terminal
    if (dup2(screen_fd, 1) == -1) {
        perror("smash error: restoration dup2 failed");
    }
    close(screen_fd);
}

void PipeCommand::execute() {
    std::string cmd_s = _trim(std::string(clean));
    std::string seperator = stderr_redirct ? "|&" : "|";

    size_t seperator_pos = cmd_s.find(seperator);
    std::string cmd1_str = _trim(cmd_s.substr(0, seperator_pos));
    std::string cmd2_str = _trim(cmd_s.substr(seperator_pos + seperator.length()));

    // creating the pipe
    int pfd[2];
    if (pipe(pfd) == -1) {
        perror("smash error: pipe failed");
        return;
    }

    // forking left command (writer)
    // maybe they expect us to not fork left command and run it in smash shell? unsure
    pid_t pid1 = fork();
    if (pid1 == -1) {
        perror("smash error: fork failed");
        close(pfd[0]); close(pfd[1]);
        return;
    }

    // child 1
    if (pid1 == 0) {
        setpgrp();

        int target_fd = stderr_redirct ? 2 : 1; // 2 is stderr, 1 is stdout
        dup2(pfd[1], target_fd);

        close(pfd[0]);
        close(pfd[1]);

        Command* cmd1 = SmallShell::getInstance().CreateCommand(cmd1_str.c_str());
        if (cmd1 != nullptr) {
            cmd1->execute();
            delete cmd1;
        }
        exit(0);
    }

    // forking right command (reader)
    pid_t pid2 = fork();
    if (pid2 == -1) {
        perror("smash error: fork failed");
        close(pfd[0]); close(pfd[1]);
        return;
    }

    // child 2
    if (pid2 == 0) {
        setpgrp();

        dup2(pfd[0], 0); // 0 is standard input

        close(pfd[0]);
        close(pfd[1]);

        Command* cmd2 = SmallShell::getInstance().CreateCommand(cmd2_str.c_str());
        if (cmd2 != nullptr) {
            cmd2->execute();
            delete cmd2;
        }
        exit(0);
    }

    close(pfd[0]);
    close(pfd[1]);

    waitpid(pid1, nullptr, 0);
    waitpid(pid2, nullptr, 0);
}

void USBInfoCommand::execute() {
    std::vector<UsbDevice> discovered_devices;

    int fd = open("/sys/bus/usb/devices", O_RDONLY | O_DIRECTORY);
    if (fd == -1) {
        std::cerr << "smash error: usbinfo: no USB devices found" << std::endl;
        return;
    }

    char buf[4096];
    long nread;

    while ((nread = syscall(SYS_getdents64, fd, buf, sizeof(buf))) > 0) {
        long buf_pos = 0;
        while (buf_pos < nread) {
            struct dirent* d = (struct dirent*)(buf + buf_pos);
            std::string name = d->d_name;

            if (name != "." && name != ".." && name.find(':') == std::string::npos) {
                std::string base_path = "/sys/bus/usb/devices/" + name;
                std::string devnum_str = readSysfsAttribute(base_path + "/devnum");

                if (devnum_str != "N/A") {
                    UsbDevice dev;
                    dev.devnum = devnum_str;
                    dev.devnum_val = std::stoi(devnum_str);

                    dev.vendor = readSysfsAttribute(base_path + "/idVendor");
                    dev.product = readSysfsAttribute(base_path + "/idProduct");
                    dev.manufacturer = readSysfsAttribute(base_path + "/manufacturer");
                    dev.product_name = readSysfsAttribute(base_path + "/product");

                    std::string power_raw = readSysfsAttribute(base_path + "/bMaxPower");
                    dev.power = (power_raw != "N/A") ? ("MaxPower: " + power_raw) : "MaxPower: N/A";

                    discovered_devices.push_back(dev);
                }
            }
            buf_pos += d->d_reclen;
        }
    }
    close(fd);

    if (discovered_devices.empty()) {
        std::cerr << "smash error: usbinfo: no USB devices found" << std::endl;
        return;
    }

    std::sort(discovered_devices.begin(), discovered_devices.end(),
              [](const UsbDevice& a, const UsbDevice& b) {
                  return a.devnum_val < b.devnum_val;
              });

    for (const auto& dev : discovered_devices) {
        std::cout << "Device " << dev.devnum << ": ID " << dev.vendor << ":" << dev.product
                  << " " << dev.manufacturer << " " << dev.product_name
                  << " " << dev.power << std::endl;
    }
}









SmallShell::SmallShell() : aliases(new unordered_map<std::string, std::string>)
, aliases_insertion_order(new vector<std::string>), jobs(new JobsList) {
    // TODO: add your implementation
}

SmallShell::~SmallShell() {
    // TODO: add your implementation
    delete aliases;
    delete aliases_insertion_order;
    delete jobs;
    delete lastPwd;
}

/**
* Creates and returns a pointer to Command class which matches the given command line (cmd_line)
*/
Command *SmallShell::CreateCommand(const char *cmd_line) {
    // For example:
    string cmd_s = _trim(string(cmd_line));

    string firstWord = cmd_s.substr(0, cmd_s.find_first_of(" \n"));

    // Redirection:
    if (firstWord != "alias") {
        // IO
        if (std::string(cmd_line).find(">>") != std::string::npos) {
            return new RedirectionCommand(cmd_line, true);
        }
        if (std::string(cmd_line).find(">") != std::string::npos) {
            return new RedirectionCommand(cmd_line, false);
        }

        // Pipe
        if (std::string(cmd_line).find("|&") != std::string::npos) {
            return new PipeCommand(cmd_line, true); // true = redirect stderr
        }
        if (std::string(cmd_line).find("|") != std::string::npos) {
            return new PipeCommand(cmd_line, false); // false = redirect stdout
        }
    }

    firstWord = cmd_s.substr(0, cmd_s.find_first_of(" \n&|>"));

    // Alias
    if (checkAliasExist(firstWord)) {
        std::string new_cmd_line = string(cmd_line);
        std::string alias_cmd = returnCommand(firstWord);
        new_cmd_line.replace(0, firstWord.length(), alias_cmd);

        Command* new_command = CreateCommand(new_cmd_line.c_str());
        if (new_command != nullptr) {
            strcpy(new_command->raw,cmd_line);
        }
        return new_command;
    }

    // Background
    bool background_flag = _isBackgroundCommand(cmd_line);
    std::string clean_cmd_s = cmd_s;
    if (background_flag) {
        char* cmd_mutable = strdup(cmd_line);
        _removeBackgroundSign(cmd_mutable);
        clean_cmd_s = _trim(string(cmd_mutable));

        free(cmd_mutable);
        firstWord = clean_cmd_s.substr(0, clean_cmd_s.find_first_of(" \n\t&|>"));
    }

    Command* cmd = nullptr;

    // Standard / Built-in
    if (firstWord == "chprompt") {
        cmd = new ChPromptCommand(clean_cmd_s.c_str());
    }

    else if (firstWord == "showpid") {
        cmd = new ShowPidCommand(clean_cmd_s.c_str());
    }

    else if (firstWord == "pwd") {
        cmd = new GetCurrDirCommand(clean_cmd_s.c_str());
    }

    else if (firstWord == "cd") {
        cmd = new ChangeDirCommand(clean_cmd_s.c_str());
    }

    else if (firstWord == "jobs") {
        cmd = new JobsCommand(clean_cmd_s.c_str());
    }

    else if (firstWord == "fg") {
        cmd = new ForegroundCommand(clean_cmd_s.c_str());
    }

    else if (firstWord == "quit") {
        cmd = new QuitCommand(clean_cmd_s.c_str());
    }

    else if (firstWord == "kill") {
        cmd = new KillCommand(clean_cmd_s.c_str());
    }

    else if (firstWord == "alias") {
        cmd = new AliasCommand(clean_cmd_s.c_str());
    }

    else if (firstWord == "unalias") {
        cmd = new UnAliasCommand(clean_cmd_s.c_str());
    }

    else if (firstWord == "unsetenv") {
        cmd = new UnSetEnvCommand(clean_cmd_s.c_str());
    }

    else if (firstWord == "sysinfo") {
        cmd = new SysInfoCommand(clean_cmd_s.c_str());
    }

    else if (firstWord == "du") {
        cmd = new DiskUsageCommand(clean_cmd_s.c_str());
    }

    else if (firstWord == "whoami") {
        cmd = new WhoAmICommand(clean_cmd_s.c_str());
    }

    else if (firstWord == "usbinfo") {
        cmd = new USBInfoCommand(clean_cmd_s.c_str());
    }

    else {
        cmd = new ExternalCommand(clean_cmd_s.c_str(), background_flag);
    }

    if (cmd != nullptr) {
        strcpy(cmd->raw, cmd_line);
    }

    return cmd;
}

void SmallShell::executeCommand(const char *cmd_line) {
    // TODO: Add your implementation here
    // for example:
    if (string(cmd_line).empty()) {
        return;
    }
    Command* cmd = CreateCommand(cmd_line);
	jobs->removeFinishedJobs();
    cmd->execute();
    delete cmd;
    // Please note that you must fork smash process for some commands (e.g., external commands....)
}

void SmallShell::run() {
    while (true) {
        std::cout << prompt << "> ";
        std::string cmd_line;
        std::getline(std::cin, cmd_line);
        executeCommand(cmd_line.c_str());
    }
}

std::string SmallShell::getPrompt() const {
    return prompt;
}

void SmallShell::chPrompt(const std::string& newPrompt) {
    prompt = newPrompt;
}

char *SmallShell::getLastPwd() const {
    return lastPwd;
}

void SmallShell::chLastPwd(char *pwd) {
    lastPwd = pwd;
}

void SmallShell::printAliases() const {
    if (aliases == nullptr) {
        return;
    }
    for (auto& alias : *aliases_insertion_order) {
        std::cout << alias << "='" << returnCommand(alias) << "'" << std::endl;
    }
}

bool SmallShell::checkAliasExist(const std::string& alias) const {
    return (aliases->find(alias) != aliases->end());
}

void SmallShell::addAlias(const std::string& alias, const std::string& cmd) {
    (*aliases)[alias] = cmd;
    aliases_insertion_order->emplace_back(alias);
}

void SmallShell::removeAlias(const std::string &alias) {
    aliases->erase(alias);
    for (auto it = aliases_insertion_order->begin(); it != aliases_insertion_order->end();) {
        if (*it == alias) {
            aliases_insertion_order->erase(it);
            break;
        }
        ++it;
    }
}

std::string SmallShell::returnCommand(const std::string &alias) const {
    return (*aliases)[alias];
}


JobEntry::JobEntry(int id, std::string cmd_line, pid_t pid) : job_id(id), og_cmd_line(cmd_line), pid(pid) {
}

void JobsList::addJob(Command *cmd, pid_t pid, bool isStopped) {
    removeFinishedJobs();
    jobs.emplace_back(max_id, string(cmd->raw), pid);
    max_id++;
}

void JobsList::removeFinishedJobs() {
    int status;
    for (auto it = jobs.begin(); it != jobs.end();) {
        pid_t result = waitpid(it->getPid(), &status, WNOHANG);
        if (result > 0) {
            if (WIFEXITED(status) || WIFSIGNALED(status)) {
                it = jobs.erase(it);
            }
            else {
                ++it;
            }
        }
        else if (result == -1) {
            it = jobs.erase(it);
            perror("smash error: waitpid failed");
        }
        else {
            ++it;
        }
    }
    updateMaxId();
}

void JobsList::printJobsList() {
    removeFinishedJobs();

    for (auto& job : jobs) {
        std::cout << "[" << job.getId() << "] " << job.getCmdLine() << std::endl;
    }
}

void JobsList::killAllJobs() {
    for (auto& job : jobs) {
        std::cout << job.getPid() << ": " << job.getCmdLine() << std::endl;
        if (kill(job.getPid(), SIGKILL) == -1) {
            perror("smash error: kill failed");
        }
    }
}

JobEntry *JobsList::getJobById(int jobId) {
    for (auto& job : jobs) {
        if (job.getId() == jobId) {
            return &job;
        }
    }
    return nullptr;
}

void JobsList::removeJobById(int jobId) {
    for (auto it = jobs.begin(); it != jobs.end(); ++it) {
        if (it->getId() == jobId) {
            jobs.erase(it);
            return;
        }
    }
    updateMaxId();
}

bool JobsList::isEmpty() const {
    return jobs.empty();
}

int JobsList::countJobs() const {
    return jobs.size();
}

void JobsList::updateMaxId() {
    if (!isEmpty()) {
        max_id = jobs.back().getId() + 1;
    }
    else {
        max_id = 1;
    }
}

JobEntry *JobsList::getLastJob() {
    return &jobs.back();
}
