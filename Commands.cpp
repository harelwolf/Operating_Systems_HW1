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

using namespace std;

const std::string WHITESPACE = " \n\r\t\f\v";

const std::vector<std::string> RESERVED = {"chprompt", "showpid", "pwd", "cd", "jobs",
"fg", "quit", "kill", "alias", "unalias", "unsetenv", "sysinfo"};

#define BUFFER_SIZE 1024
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
    /*
    for (int i = 0; i < 20; i++) {
        argv[i] = nullptr;
    }*/
    getArgs(cmd_line);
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

QuitCommand::QuitCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {
}

AliasCommand::AliasCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {
}

UnAliasCommand::UnAliasCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {
}

UnSetEnvCommand::UnSetEnvCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {
}

SysInfoCommand::SysInfoCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {
}











void Command::getArgs(const char *cmd_line) {
    argc = _parseCommandLine(cmd_line, argv);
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

void QuitCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();
    // for jobs later

    if (getArgc() > 1 && string(getArgv(1)) == "kill") {
        int killedJobs = 0;
        std::cout << smash.getPrompt() << ": sending SIGKILL to " << killedJobs << " jobs:" << std::endl;
        // kill all jobs
        // std::count << pid of killed job << their cmd_line << std::endl;
    }
    exit(0); // unsure about this value
}

void AliasCommand::execute() {
    SmallShell &smash = SmallShell::getInstance();

    if (getArgc() == 1) {
        smash.printAliases();
    }
    else if (getArgc() > 2) {
        std::cerr << "smash error: alias: invalid alias format" << std::endl;
    }
    else {
        // parse the given alias
        std::regex pattern(R"(([a-zA-Z0-9_]+)='([^']*)'$)");
        std::smatch matches;
        std::string str = getArgv(1);
        // the string im trying to match is "alias xd='pwd'"

        if (!std::regex_match(str, matches, pattern)) {
            //the alias is wrong format
            std::cerr << "smash error: alias: invalid alias format" << std::endl;
        }
        else if (smash.checkAliasExist(matches[1]) ||
            std::find(RESERVED.begin(), RESERVED.end(), matches[1]) != RESERVED.end()) {
            //the alias already exists or is a reserved command (maybe different if)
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
    utsname* buf;
    if (uname(buf) == -1) {
        //handle syscall error
    }
    else {

    }
}








SmallShell::SmallShell() : aliases(new unordered_map<std::string, std::string>) {
    // TODO: add your implementation
}

SmallShell::~SmallShell() {
    // TODO: add your implementation
    delete aliases;
}

/**
* Creates and returns a pointer to Command class which matches the given command line (cmd_line)
*/
Command *SmallShell::CreateCommand(const char *cmd_line) {
    // For example:

    string cmd_s = _trim(string(cmd_line));
    string firstWord = cmd_s.substr(0, cmd_s.find_first_of(" \n"));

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

    if (firstWord == "quit") {
        return new QuitCommand(cmd_line);
    }

    if (firstWord == "alias") {
        return new AliasCommand(cmd_line);
    }

    if (checkAliasExist(firstWord)) {
        std::string new_cmd_line = string(cmd_line);
        std::string alias_cmd = returnCommand(firstWord);
        new_cmd_line.replace(new_cmd_line.find(firstWord), firstWord.length(), alias_cmd);

        return CreateCommand(new_cmd_line.c_str());
    }

    if (firstWord == "unalias") {
        return new UnAliasCommand(cmd_line);
    }

    if (firstWord == "unsetenv") {
        return new UnSetEnvCommand(cmd_line);
    }

    /*
    else if ...
    .....
    else {
      return new ExternalCommand(cmd_line);
    }
    */
    return nullptr;
}

void SmallShell::executeCommand(const char *cmd_line) {
    // TODO: Add your implementation here
    // for example:
    if (string(cmd_line).empty()) {
        return;
    }
    Command* cmd = CreateCommand(cmd_line);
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
