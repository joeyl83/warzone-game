// Command processing module
// Contains Command, CommandProcessor, FileLineReader and FileCommandProcessorAdapter.
// 1.3.1 Everything for Part 1 is in this file duo (CommandProcessing.h / CommandProcessing.cpp) and no other files.
// 1.2.7 All classes are declared in this header, all functions are implemented in the .cpp (no inline functions).
#ifndef COMMANDPROCESSING_H
#define COMMANDPROCESSING_H

#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include "LoggingObserver.h"

namespace Warzone {

// ============================= COMMAND =========================================
// A command typed by the user (for example "loadmap canada.map") and the effect it had.
// 1.3.2 Class Command (see the design in the assignment handout).
class Command : public Subject, public ILoggable { 
    private:
        std::string commandText; // the full text, for example "addplayer Alice"
        std::string effect;      // what happened when the command was handled

    public:
        // Constructor, copy constructor, assignment operator and destructor
        Command(const std::string& text);
        Command(const Command& other);
        Command& operator=(const Command& other);
        ~Command();

        // Getters: full text, first word, rest of the text, and saved effect
        std::string getCommandText() const;
        std::string getName() const;     // first word, for example "addplayer"
        std::string getArgument() const; // rest of the text, for example "Alice"
        std::string getEffect() const;
        // 1.3.6 Saves the effect of the command as a string.
        void saveEffect(const std::string& newEffect);
        // Returns a string describing the command for logging.
        std::string stringToLog() override;
        friend std::ostream& operator<<(std::ostream& out, const Command& command);
};

// ============================= TOURNAMENT CONFIG ===============================
// The validated settings of one tournament command, handed to the GameEngine.
// Grading sheet 2.3.1: the tournament command is processed in this file duo, but only the
// parsing and validation happen here; the engine (Joey) plays the games.
// List convention: lists are separated by commas with no spaces (-M a.map,b.map).
class TournamentConfig {
    private:
        std::vector<std::string> mapFiles;      // 1 to 5 different map files (-M)
        std::vector<std::string> strategyNames; // 2 to 4 different computer strategies (-P)
        int gamesPerMap;                        // 1 to 5 games on each map (-G)
        int maxTurns;                           // 10 to 50 turns before a draw (-D)

    public:
        // Grading sheet 2.2.10: constructors, copy constructor, assignment operator and destructor
        TournamentConfig();
        TournamentConfig(const std::vector<std::string>& maps, const std::vector<std::string>& strategies,
                         int games, int turns);
        TournamentConfig(const TournamentConfig& other);
        TournamentConfig& operator=(const TournamentConfig& other);
        ~TournamentConfig();

        // Getters used by the GameEngine
        const std::vector<std::string>& getMapFiles() const;
        const std::vector<std::string>& getStrategyNames() const; // "Aggressive", "Benevolent", "Neutral", "Cheater"
        int getGamesPerMap() const;
        int getMaxTurns() const;

        // The "Tournament mode: M / P / G / D" header of the results report (same layout as the assignment)
        std::string getSummary() const;

        // Grading sheet 2.2.10: stream insertion operator
        friend std::ostream& operator<<(std::ostream& out, const TournamentConfig& config);
};

// ============================= COMMAND PROCESSOR ===============================
// Reads commands (from the console), stores them and validates them.
// 1.3.2 Class CommandProcessor (see the design in the assignment handout).
class CommandProcessor : public Subject, public ILoggable {
    private:
        // 1.2.4 The list of commands is kept in the command processor (the processor owns the commands).
        std::vector<Command*> commands;

        // Grading sheet 2.2.8: user-defined class member kept as a pointer (owned, deleted in the destructor).
        // Holds the settings of the last tournament command that passed validation.
        TournamentConfig* tournamentConfig;

        // Grading sheet 2.2.2: checks the arguments of a tournament command; saves an error as the effect if invalid.
        bool parseTournament(Command* command);

    protected:
        // 1.3.4 Protected method that reads one line from the console. Returns "" when there is no more input.
        // It is virtual so that the adapter can read from a file instead.
        virtual std::string readCommand();

        // 1.3.5 Protected method that creates a Command from the text and saves it in the list of commands.
        Command* saveCommand(const std::string& text);

    public:
        // Constructors, assignment operator and destructor (the destructor deletes the commands)
        CommandProcessor();
        CommandProcessor(const CommandProcessor& other);
        CommandProcessor& operator=(const CommandProcessor& other);
        virtual ~CommandProcessor();
        // Returns a string
        std::string stringToLog() override;
        // 1.3.3 Public method the GameEngine (or a Player) calls to read and save the next command.
        // Returns nullptr when there is no more input.
        Command* getCommand();

        // Grading sheet 2.3.1: after validate() accepted a tournament command, the GameEngine reads the settings here.
        // The pointer stays valid until the next tournament command (copy it if you need to keep it). nullptr if none.
        const TournamentConfig* getTournamentConfig() const;

        // 1.3.7 / 1.2.5 Checks if the command is valid in the given state.
        // If it is not, an error message is saved in the command's effect.
        bool validate(Command* command, const std::string& currentState);

        // Returns the state reached after a valid command ("exit" for quit).
        std::string getNextState(const std::string& commandName) const;

        friend std::ostream& operator<<(std::ostream& out, const CommandProcessor& processor);
};

// ============================= FILE LINE READER ================================
// Adaptee: knows how to read lines from a text file.
// 1.3.2 Class FileLineReader (the adaptee of the adapter design pattern).
class FileLineReader {
    private:
        std::string fileName;
        std::ifstream fileStream;
        int linesRead; // number of lines already read, used when copying

        // Helper used when copying: reopens the file and skips the lines already read
        void openAndSkipLines(int numberOfLines);

    public:
        // Constructors, assignment operator and destructor (the file is opened and closed here)
        FileLineReader(const std::string& fileName);
        FileLineReader(const FileLineReader& other);
        FileLineReader& operator=(const FileLineReader& other);
        ~FileLineReader();

        // Tells if the file could be opened
        bool isOpen() const;
        // Returns the next non-empty line, or "" at the end of the file.
        std::string readLineFromFile();

        friend std::ostream& operator<<(std::ostream& out, const FileLineReader& reader);
};

// ============================= FILE ADAPTER ====================================
// Adapter: same interface as CommandProcessor, but the commands come from a file.
// 1.3.2 Class FileCommandProcessorAdapter (the adapter of the adapter design pattern).
class FileCommandProcessorAdapter : public CommandProcessor {
    private:
        // 1.2.6 Data member of user-defined class type is a pointer (owned by the adapter).
        FileLineReader* fileLineReader;

        // 1.2.3 Overrides readCommand() so the commands are read from a file.
        std::string readCommand() override;

    public:
        // Constructors, assignment operator and destructor (the destructor deletes the FileLineReader)
        FileCommandProcessorAdapter(const std::string& fileName);
        FileCommandProcessorAdapter(const FileCommandProcessorAdapter& other);
        FileCommandProcessorAdapter& operator=(const FileCommandProcessorAdapter& other);
        ~FileCommandProcessorAdapter() override;

        // Tells if the command file could be opened
        bool isFileOpen() const;

        friend std::ostream& operator<<(std::ostream& out, const FileCommandProcessorAdapter& adapter);
};

}

#endif