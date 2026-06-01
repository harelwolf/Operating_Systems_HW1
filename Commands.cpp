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
#include <sys/sysinfo.h>
#include <time.h>
#include <sys/syscall.h>
#include <sys/stat.h>
#include <dirent.h>
#include <pwd.h>

using namespace std;

const std::string WHITESPACE = " \n\r\t\f\v";

const std::vector<std::string> RESERVED = {"chprompt", "showpid", "pwd", "cd", "jobs",
"fg", "quit", "kill", "alias", "unalias", "unsetenv", "sysinfo"};

#define BUFFER_SIZE 1024
#define LARGER_BUFFER_SIZE 4096
extern char** __environ;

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
    //getArgs(cmd_line);
    strcpy(raw, cmd_line);
    if (_isBackgroundCommand(raw)) {
        _removeBackgroundSign(raw);
    }
    argc = _parseCommandLine(_trim(string(raw)).c_str(), argv);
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









void ShowPidCommand::execute() {
    std::cout << "smash pid is " << getpid() << std::endl;

    // ADD ERROR HANDLING FOR SYSCALL
}

void GetCurrDirCommand::execute() {
    char buf[PATH_MAX];
    std::cout << getcwd(buf, PATH_MAX) << std::endl;

    // ADD ERROR HANDLING FOR SYSCALL
}

void ChPromptCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();

    if (getArgc() == 1) {
        smash.chPrompt(std::string("smash"));
    }
    else {
        smash.chPrompt(std::string(getArgv(1)));
    }
}

void ChangeDirCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();

    char* currPwd = new char[PATH_MAX];
    getcwd(currPwd, PATH_MAX);

    if (getArgc() == 1) {
        return;
    }
    if (getArgc() > 2) {
        std::cerr << "smash error: cd: too many arguments" << std::endl;
    }
    else if (string(getArgv(1)) == "-") {
        if (smash.getLastPwd() == nullptr) {
            std::cerr << "smash error: cd: OLDPWD not set" << std::endl;
        }
        else {
            if (chdir(smash.getLastPwd()) == 0) {
                delete smash.getLastPwd();
                smash.chLastPwd(currPwd);
            }
            else {
                // ADD ERROR HANDLING FOR SYSCALL
            }
        }
    }
    else {
        if (chdir(getArgv(1)) == 0) {
            delete smash.getLastPwd();
            smash.chLastPwd(currPwd);
        }
        else {
            // ADD ERROR HANDLING FOR SYSCALL
        }
    }
}

void JobsCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();

    //std::cout << "hello" << std::endl;

    smash.jobs->printJobsList();
}

void ForegroundCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();

    std::regex pattern(R"(fg(?:\s+([0-9]+))?$)");
    std::smatch matches;
    std::string str = raw;

    if (!std::regex_match(str, matches, pattern)) {
        std::cerr << "smash error: fg: invalid arguments" << std::endl;
    }
    else {
        if (matches[1].matched) {
            JobEntry* job = smash.jobs->getJobById(stoi(matches[1]));
            if (job == nullptr) {
                std::cerr << "smash error: fg: job-id" << matches[1] << " does not exist" << std::endl;
            }
            else {
                int status;
                if (waitpid(job->getPid(), &status, 0) == -1) {
                    // handle error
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
            int status;
            if (waitpid(job->getPid(), &status, 0) == -1) {
                // handle error
                perror("smash error: waitpid failed");
            }
        }
    }
}

void QuitCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();

    if (getArgc() > 1 && string(getArgv(1)) == "kill") {
        std::cout << smash.getPrompt() << ": sending SIGKILL to " << smash.jobs->countJobs() << " jobs:" << std::endl;
        smash.jobs->killAllJobs();
    }
    exit(0); // unsure about this value
}

void KillCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();

    std::regex pattern(R"(kill\s+(-[0-9]+)\s+([0-9]+)$)");
    std::smatch matches;
    std::string str = raw;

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
                // handle error
            }
            smash.jobs->removeJobById(job->getId());
        }
    }
}

void AliasCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();

    if (getArgc() == 1) {
        smash.printAliases();
    }
    else {
        // parse the given alias
        std::regex pattern(R"(alias ([a-zA-Z0-9_]+)='([^']*)'$)");
        std::smatch matches;
        std::string str = raw;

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

    if (getArgc() == 1) {
        std::cerr << "smash error: unalias: not enough arguments" << std::endl;
    }
    else {
        for (int i = 1; i < getArgc(); i++) {
            if (!smash.checkAliasExist(getArgv(i))) {
                std::cerr << "smash error: unalias: " << getArgv(i) << " alias does not exist" << std::endl;
            }
            else {
                smash.removeAlias(getArgv(i));
            }
        }
    }
}

void UnSetEnvCommand::execute() {
    if (getArgc() == 1) {
        std::cerr << "smash error: unsetenv: not enough arguments" << std::endl;
    }
    else {
        // opening environ file
        int pid = getpid(); // add syscall error handling
        std::string path = "/proc/" + to_string(pid) + "/environ";
        int fd = open(path.c_str(), O_RDONLY); // add syscall error handling (open)

        // reading file
        std::string contents;
        char buf[BUFFER_SIZE];
        ssize_t bytes_read;
        while ((bytes_read = read(fd, buf, BUFFER_SIZE)) > 0) {
            contents.append(buf, bytes_read);
        }
        if (bytes_read == -1) {
            // add syscall error handling (read)
        }

        // looking for the variables
        for (int i = 1; i < getArgc(); i++) {
            std::string target = string(getArgv(i)) + "=";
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
                std::cerr << "smash error: unsetenv: " << getArgv(i) << " does not exist" << std::endl;
                break;
            }
        }

        close(fd);
    }
}

void SysInfoCommand::execute() {
    utsname buf;
    if (uname(&buf) == -1) {
        //handle syscall error
    }

    struct sysinfo info;
    if (sysinfo(&info) == -1) {
        //handle
    }

    time_t curr_time = time(nullptr);
    if (curr_time == time_t(-1)) {
        //handle
    }
    curr_time = curr_time - info.uptime;
    std::tm* boot_time = std::localtime(&curr_time);

    std::cout << "System: " << buf.sysname << std::endl;
    std::cout << "Hostname: " << buf.nodename << std::endl;
    std::cout << "Kernel: " << buf.release << std::endl;
    std::cout << "Architecture: " << buf.machine << std::endl;
    std::cout << "Boot Time: " << std::put_time(boot_time, "%Y-%m-%d %H:%M:%S") << std::endl;
}

void ExternalCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();
    bool complex_flag = false;

    // checking if command is complex
    if (string(raw).find_first_of("*?") != std::string::npos) {
        complex_flag = true;
    }

    pid_t pid = fork();
    if (pid < 0) {
        // handle error
    }

    // running the child
    else if (pid == 0) {
        setpgrp();
        if (complex_flag == false) {
            if (execvp(argv[0], argv) == -1) {
                // handle error

                exit(1);
            }
        }
        else {
            // making a new bash command
            char* new_args[4];
            new_args[0] = (char*)("/bin/bash");
            new_args[1] = (char*)("-c");
            new_args[2] = raw;
            new_args[3] = nullptr;
            if (execv(new_args[0], new_args) == -1) {
                // handle error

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
                // handle error
                perror("smash error: waitpid failed");
            }

            smash.setForegroundPid(0);
        }
    }
}

long long getDirectorySize(std::string path);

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

    long long total_bytes = getDirectorySize(path);

    long long total_kb = (total_bytes + 1023) / 1024;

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








SmallShell::SmallShell() : aliases(new unordered_map<std::string, std::string>), jobs(new JobsList) {
    // TODO: add your implementation
}

SmallShell::~SmallShell() {
    // TODO: add your implementation
    delete aliases;
    delete jobs;
}

/**
* Creates and returns a pointer to Command class which matches the given command line (cmd_line)
*/
Command *SmallShell::CreateCommand(const char *cmd_line) {
    // For example:
    string cmd_s = _trim(string(cmd_line));
    string firstWord = cmd_s.substr(0, cmd_s.find_first_of(" \n"));

    // unsure if needs to be before the removal of background sign
    // cases of "xd&" and "xd &" are different
    if (checkAliasExist(firstWord)) {
        std::string new_cmd_line = string(cmd_line);
        std::string alias_cmd = returnCommand(firstWord);
        new_cmd_line.replace(new_cmd_line.find(firstWord), firstWord.length(), alias_cmd);

        Command* new_command = CreateCommand(new_cmd_line.c_str());
        if (new_command != nullptr) {
            strcpy(new_command->raw,cmd_line);
        }
        return new_command;
    }

    bool background_flag = false;
    if (_isBackgroundCommand(cmd_line)) {
        background_flag = true;
        char* cmd_mutable = strdup(cmd_line);
        _removeBackgroundSign(cmd_mutable);

        cmd_s = _trim(string(cmd_mutable));
        firstWord = cmd_s.substr(0, cmd_s.find_first_of(" \n"));
        free(cmd_mutable);
    }


    if (firstWord == "chprompt") {
        return new ChPromptCommand(cmd_line);
    }

    if (firstWord == "showpid") {
        return new ShowPidCommand(cmd_line);
    }

    if (firstWord == "pwd") {
        return new GetCurrDirCommand(cmd_line);
    }

    if (firstWord == "cd") {
        return new ChangeDirCommand(cmd_line);
    }

    if (firstWord == "jobs") {
        return new JobsCommand(cmd_line);
    }

    if (firstWord == "fg") {
        return new ForegroundCommand(cmd_line);
    }

    if (firstWord == "quit") {
        return new QuitCommand(cmd_line);
    }

    if (firstWord == "kill") {
        return new KillCommand(cmd_line);
    }

    if (firstWord == "alias") {
        return new AliasCommand(cmd_line);
    }

    if (firstWord == "unalias") {
        return new UnAliasCommand(cmd_line);
    }

    if (firstWord == "unsetenv") {
        return new UnSetEnvCommand(cmd_line);
    }

    if (firstWord == "sysinfo") {
        return new SysInfoCommand(cmd_line);
    }

    if (firstWord == "du") {
        return new DiskUsageCommand(cmd_line);
    }

    if (firstWord == "whoami") {
        return new WhoAmICommand(cmd_line);
    }

    else {
        return new ExternalCommand(cmd_line, background_flag);
    }

    return nullptr;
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
    for (auto& [alias, cmd] : *aliases) {
        std::cout << alias << "='" << cmd << "'" << std::endl;
    }
}

bool SmallShell::checkAliasExist(const std::string& alias) const {
    return (aliases->find(alias) != aliases->end());
}

void SmallShell::addAlias(const std::string& alias, const std::string& cmd) {
    (*aliases)[alias] = cmd;
}

void SmallShell::removeAlias(const std::string &alias) {
    aliases->erase(alias);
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
            // handle error i think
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
            // handle error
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


long long getDirectorySize(std::string path) {
    long long total_bytes = 0;

    struct stat stat_local;
    if (lstat(path.c_str(), &stat_local) == -1) {
        // maybe handle error?
        return 0;
    }
    total_bytes += stat_local.st_size;

    if (S_ISDIR(stat_local.st_mode) && !S_ISLNK(stat_local.st_mode)) {
        int fd = open(path.c_str(), O_RDONLY | O_DIRECTORY);
        if (fd == -1) {
            // again maybe handle error?
            return total_bytes;
        }

        char buf[LARGER_BUFFER_SIZE];
        long nread;
        while ((nread = syscall(SYS_getdents64, fd, buf, sizeof(buf))) > 0) {
            long buf_pos = 0;
            while (buf_pos < nread) {
                struct dirent* d = (struct dirent*)(buf + buf_pos);
                std::string name = d->d_name;

                if (name != "." && name != "..") {
                    std::string sub_path = path;
                    if (sub_path.back() != '/') {
                        sub_path += "/";
                    }
                    sub_path += name;

                    total_bytes += getDirectorySize(sub_path);
                }
                buf_pos += d->d_reclen;
            }
        }
        close(fd);
    }

    return total_bytes;
}





/* THINGS TO DO
 * add all the missing error handlers
 * add the Map <-> Vector for the aliases so they print in insertion order
 * add IO and PIPES
 * add bonus USBINFO
 *
 * RUN THE GOD DAMN TESTS
 * i dont remember anything else
 * go over all the comments i left laying around
 * */