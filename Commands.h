// Ver: 04-11-2025
#ifndef SMASH_COMMAND_H_
#define SMASH_COMMAND_H_

#include <list>
#include <unordered_map>
#include <vector>

#define COMMAND_MAX_LENGTH (200)
#define COMMAND_MAX_ARGS (20)

class Command {
    // TODO: Add your data members


public:
    Command(const char *cmd_line);

    virtual ~Command();

    virtual void execute() = 0;

    //virtual void prepare();
    //virtual void cleanup();
    // TODO: Add your extra methods if needed
    //void getArgs(const char *cmd_line);
    int getArgc() const {return argc;}
    char* getArgv(int i) {return argv[i];}
    //std::string getRaw() const {return raw;}

    char* argv[COMMAND_MAX_ARGS];
    int argc = 0;
    char raw[COMMAND_MAX_LENGTH];
};

class BuiltInCommand : public Command {
public:
    BuiltInCommand(const char *cmd_line);

    virtual ~BuiltInCommand() = default;
};

class ExternalCommand : public Command {
public:
    bool background = 0;
    ExternalCommand(const char *cmd_line, bool background);

    virtual ~ExternalCommand() {
    }

    void execute() override;
};


class RedirectionCommand : public Command {
    // TODO: Add your data members
public:
    explicit RedirectionCommand(const char *cmd_line);

    virtual ~RedirectionCommand() {
    }

    void execute() override;
};

class PipeCommand : public Command {
    // TODO: Add your data members
public:
    PipeCommand(const char *cmd_line);

    virtual ~PipeCommand() {
    }

    void execute() override;
};

class DiskUsageCommand : public Command {
public:
    DiskUsageCommand(const char *cmd_line);

    virtual ~DiskUsageCommand() {
    }

    void execute() override;
};

class WhoAmICommand : public Command {
public:
    WhoAmICommand(const char *cmd_line);

    virtual ~WhoAmICommand() {
    }

    void execute() override;
};

class USBInfoCommand : public Command {
    // TODO: Add your data members **BONUS: 10 Points**
public:
    USBInfoCommand(const char *cmd_line);

    virtual ~USBInfoCommand() {
    }

    void execute() override;
};

class ChangeDirCommand : public BuiltInCommand {
    // TODO: Add your data members
public:
    ChangeDirCommand(const char *cmd_line);

    virtual ~ChangeDirCommand() {
    }

    void execute() override;
};

class GetCurrDirCommand : public BuiltInCommand {
public:
    GetCurrDirCommand(const char *cmd_line);

    virtual ~GetCurrDirCommand() = default;

    void execute() override;
};

class ShowPidCommand : public BuiltInCommand {
public:
    ShowPidCommand(const char *cmd_line);

    virtual ~ShowPidCommand() = default;

    void execute() override;
};

class ChPromptCommand : public BuiltInCommand {
public:
    ChPromptCommand(const char *cmd_line);

    virtual ~ChPromptCommand() = default;

    void execute() override;
};

class JobsList;

class QuitCommand : public BuiltInCommand {
    // TODO: Add your data members
public:
    QuitCommand(const char *cmd_line);

    virtual ~QuitCommand() {
    }

    void execute() override;
};

class JobEntry {
    // TODO: Add your data members
    int job_id;
    std::string og_cmd_line; // unsure how to provide raw since im already trimming the cmd_line
    // maybe we add it in main shell loop?
    pid_t pid;
    // bool isStopped; // unsure about this

public:
    JobEntry(int id, std::string cmd_line, pid_t pid);
    ~JobEntry() = default;

    int getId () const {return job_id;}
    std::string getCmdLine() const {return og_cmd_line;}
    pid_t getPid() const {return pid;}
};

class JobsList {
    // TODO: Add your data members
    std::vector<JobEntry> jobs;
    int max_id = 1;
public:
    JobsList() = default;

    ~JobsList() = default;

    void addJob(Command *cmd, pid_t pid, bool isStopped = false);

    void printJobsList();

    void killAllJobs();

    void removeFinishedJobs();

    JobEntry *getJobById(int jobId);

    void removeJobById(int jobId);

    JobEntry *getLastJob();

    JobEntry *getLastStoppedJob(int *jobId);

    bool isEmpty() const;
    int countJobs() const;
    void updateMaxId();

    // TODO: Add extra methods or modify exisitng ones as needed
};

class JobsCommand : public BuiltInCommand {
    // TODO: Add your data members
public:
    JobsCommand(const char *cmd_line);

    virtual ~JobsCommand() {
    }

    void execute() override;
};

class KillCommand : public BuiltInCommand {
    // TODO: Add your data members
public:
    KillCommand(const char *cmd_line);

    virtual ~KillCommand() {
    }

    void execute() override;
};

class ForegroundCommand : public BuiltInCommand {
    // TODO: Add your data members
public:
    ForegroundCommand(const char *cmd_line);

    virtual ~ForegroundCommand() {
    }

    void execute() override;
};

class AliasCommand : public BuiltInCommand {
public:
    AliasCommand(const char *cmd_line);

    virtual ~AliasCommand() {
    }

    void execute() override;
};

class UnAliasCommand : public BuiltInCommand {
public:
    UnAliasCommand(const char *cmd_line);

    virtual ~UnAliasCommand() {
    }

    void execute() override;
};

class UnSetEnvCommand : public BuiltInCommand {
public:
    UnSetEnvCommand(const char *cmd_line);

    virtual ~UnSetEnvCommand() {
    }

    void execute() override;
};

class SysInfoCommand : public BuiltInCommand {
public:
    SysInfoCommand(const char *cmd_line);

    virtual ~SysInfoCommand() {
    }

    void execute() override;
};

class SmallShell {
private:
    // TODO: Add your data members
    std::string prompt = "smash";
    char* lastPwd = nullptr;
    std::unordered_map<std::string, std::string>* aliases = nullptr;
    // might have to add vector to keep insertion order
    // WE DO HAVE TO ADD SOMETHING TO KEEP INSERTION ORDER!!!
    pid_t foreground_pid = 0;
    SmallShell();

public:
    Command *CreateCommand(const char *cmd_line);

    SmallShell(SmallShell const &) = delete; // disable copy ctor
    void operator=(SmallShell const &) = delete; // disable = operator
    static SmallShell &getInstance() // make SmallShell singleton
    {
        static SmallShell instance; // Guaranteed to be destroyed.
        // Instantiated on first use.
        return instance;
    }

    ~SmallShell();

    void executeCommand(const char *cmd_line);

    // TODO: add extra methods as needed
    void run();

    std::string getPrompt() const;
    void chPrompt(const std::string& newPrompt);

    char* getLastPwd () const;
    void chLastPwd (char* pwd);

    JobsList* jobs = nullptr;

    void printAliases() const;
    bool checkAliasExist(const std::string& alias) const;
    void addAlias(const std::string& alias, const std::string& cmd);
    void removeAlias(const std::string& alias);
    std::string returnCommand(const std::string& alias) const; // command of alias

    void setForegroundPid(pid_t pid) {foreground_pid = pid;}
    pid_t getForegroundPid() const {return foreground_pid;}
};

#endif //SMASH_COMMAND_H_
