#include "CommandProcessing.h"
#include <algorithm>
#include <cctype>
#include <sstream>

using std::string;
using std::ostream;
using std::cin;
using std::endl;

namespace Warzone {

// 1.5.1 Helper (only used in this file): removes spaces, tabs and '\r' at both ends of a line
static string trimText(const string& text) {
    const string whitespace = " \t\r\n";
    size_t start = text.find_first_not_of(whitespace);
    if (start == string::npos) {
        return "";
    }
    size_t end = text.find_last_not_of(whitespace);
    return text.substr(start, end - start + 1);
}

// =========================================================================
// COMMAND
// 1.2.8 Command has a constructor, copy constructor, assignment operator, destructor and operator<<.
// =========================================================================

// Constructor: creates a command from its text, with no effect yet
Command::Command(const string& text) {
    commandText = text;
    effect = "";
}

// Copy constructor: copies the text and the effect of another command
Command::Command(const Command& other) {
    commandText = other.commandText;
    effect = other.effect;
}

// Assignment operator: copies the text and the effect of another command
Command& Command::operator=(const Command& other) {
    if (this != &other) {
        commandText = other.commandText;
        effect = other.effect;
    }
    return *this;
}

// Destructor: a Command only holds strings, so there is nothing to delete
Command::~Command() {
}

// Getter: returns the full text of the command
string Command::getCommandText() const {
    return commandText;
}

// The name is everything before the first space
string Command::getName() const {
    size_t space = commandText.find_first_of(" \t");
    if (space == string::npos) {
        return commandText;
    }
    return commandText.substr(0, space);
}

// The argument is everything after the first space (empty if there is none)
string Command::getArgument() const {
    size_t space = commandText.find_first_of(" \t");
    if (space == string::npos) {
        return "";
    }
    return trimText(commandText.substr(space + 1));
}

// Getter: returns the effect saved for the command (empty if none yet)
string Command::getEffect() const {
    return effect;
}

// 1.3.6 Saves the effect of the command (for example an error message when it is invalid).
void Command::saveEffect(const string& newEffect) {
    effect = newEffect;
    notify(this);
}
// Returns the command text and its effect as a log message.
string Command::stringToLog() {
    return "Command: " + commandText + " | Effect: " + effect;
}
// Stream insertion operator: prints the command and its effect
ostream& operator<<(ostream& out, const Command& command) {
    out << "Command: " << command.commandText;
    if (!command.effect.empty()) {
        out << " | Effect: " << command.effect;
    }
    return out;
}

// =========================================================================
// COMMAND PROCESSOR
// 1.2.8 CommandProcessor has a copy constructor, assignment operator and operator<<.
// 1.2.9 No memory leaks: the destructor deletes every Command the processor owns.
// =========================================================================

// Default constructor: creates a processor with an empty list of commands
CommandProcessor::CommandProcessor() {
    tournamentConfig = nullptr;
}

// Deep copy: every command is duplicated
CommandProcessor::CommandProcessor(const CommandProcessor& other) {
    // Grading sheet 2.2.10: deep copy of the tournament settings too
    tournamentConfig = other.tournamentConfig ? new TournamentConfig(*other.tournamentConfig) : nullptr;
    for (Command* command : other.commands) {
        commands.push_back(new Command(*command));
    }
}

// Assignment operator: deletes the current commands, then deep copies the other ones
CommandProcessor& CommandProcessor::operator=(const CommandProcessor& other) {
    if (this != &other) {
        // Grading sheet 2.2.10: free the old settings, then deep copy the other ones
        delete tournamentConfig;
        tournamentConfig = other.tournamentConfig ? new TournamentConfig(*other.tournamentConfig) : nullptr;

        for (Command* command : commands) {
            delete command;
        }
        commands.clear();

        for (Command* command : other.commands) {
            commands.push_back(new Command(*command));
        }
    }
    return *this;
}

// Destructor: deletes all the commands owned by the processor
CommandProcessor::~CommandProcessor() {
    // Grading sheet 2.2.11: no leak, the processor owns the tournament settings
    delete tournamentConfig;
    tournamentConfig = nullptr;
    for (Command* command : commands) {
        delete command;
    }
    commands.clear();
}

// 1.2.2 / 1.3.4 Reads one command from the console, ignoring empty lines. Returns "" if the input is over.
string CommandProcessor::readCommand() {
    string line;
    while (std::getline(cin, line)) {
        line = trimText(line);
        if (!line.empty()) {
            return line;
        }
    }
    return "";
}

// 1.2.4 / 1.3.5 Saves the command in the list of commands of the processor.
Command* CommandProcessor::saveCommand(const string& text) {
    Command* command = new Command(text);
    commands.push_back(command);
    notify(this);
    return command;
}

// Returns the most recently saved command as a log message.
string CommandProcessor::stringToLog() {
    if (commands.empty()) {
        return "No commands saved";
    }

    return "Command saved: " + commands.back()->getCommandText();
}

// 1.3.3 Public method used by other objects (GameEngine, Player) to read and save the next command
Command* CommandProcessor::getCommand() {
    string text = readCommand();
    if (text.empty()) {
        return nullptr;
    }
    return saveCommand(text);
}

// 1.2.5 / 1.3.7 Checks the command against the table of commands and the state they are valid in.
// 1.1.2 The table of valid states follows the command table of the assignment.
// If the command is not valid, an error message is saved in its effect.
bool CommandProcessor::validate(Command* command, const string& currentState) {
    if (command == nullptr) {
        return false;
    }

    string name = command->getName();
    bool validInState = false;
    bool needsArgument = false;

    if (name == "loadmap") {
        validInState = (currentState == "start" || currentState == "maploaded");
        needsArgument = true;
    }
    else if (name == "validatemap") {
        validInState = (currentState == "maploaded");
    }
    else if (name == "addplayer") {
        validInState = (currentState == "mapvalidated" || currentState == "playersadded");
        needsArgument = true;
    }
    else if (name == "gamestart") {
        validInState = (currentState == "playersadded");
    }
    else if (name == "tournament") {
        // Grading sheet 2.2.1 / 2.2.2: only accepted in the start state, and it always needs its options
        validInState = (currentState == "start");
        needsArgument = true;
    }
    else if (name == "replay" || name == "quit") {
        validInState = (currentState == "win");
    }
    else {
        command->saveEffect("Error: '" + name + "' is not a known command.");
        return false;
    }

    if (!validInState) {
        command->saveEffect("Error: '" + name + "' is not valid in state '" + currentState + "'.");
        return false;
    }

    if (needsArgument && command->getArgument().empty()) {
        command->saveEffect("Error: '" + name + "' needs an argument.");
        return false;
    }

    // Commands that take no argument (validatemap, gamestart, replay, quit) are rejected if one is given
    if (!needsArgument && !command->getArgument().empty()) {
        command->saveEffect("Error: '" + name + "' does not accept arguments.");
        return false;
    }

    // Grading sheet 2.2.2: a tournament with bad options is rejected here and never reaches the engine
    if (name == "tournament") {
        return parseTournament(command);
    }

    return true;
}

// 1.1.2 The state reached after each valid command (see the table in the assignment)
string CommandProcessor::getNextState(const string& commandName) const {
    if (commandName == "loadmap") {
        return "maploaded";
    }
    if (commandName == "validatemap") {
        return "mapvalidated";
    }
    if (commandName == "addplayer") {
        return "playersadded";
    }
    if (commandName == "gamestart") {
        return "assignreinforcement";
    }
    if (commandName == "tournament") {
        // The engine plays the whole tournament from the start state and comes back to it
        return "start";
    }
    if (commandName == "replay") {
        return "start";
    }
    if (commandName == "quit") {
        return "exit";
    }
    return "";
}

// Stream insertion operator: prints all the commands saved in the processor
ostream& operator<<(ostream& out, const CommandProcessor& processor) {
    out << "CommandProcessor with " << processor.commands.size() << " command(s):" << endl;
    for (Command* command : processor.commands) {
        out << "  " << *command << endl;
    }
    return out;
}

// =========================================================================
// TOURNAMENT CONFIG AND TOURNAMENT COMMAND PARSING
// Grading sheet 2.3.1: everything about processing the tournament command lives in this file.
// =========================================================================

// Joins the items with ", " like in the example report of the assignment ("Map1, Map2")
static string joinWithCommas(const std::vector<string>& items) {
    string joined;
    for (size_t i = 0; i < items.size(); i++) {
        if (i > 0) {
            joined += ", ";
        }
        joined += items[i];
    }
    return joined;
}

// Cuts the text at the spaces (the options -M -P -G -D and their values)
static std::vector<string> splitWords(const string& text) {
    std::istringstream stream(text);
    std::vector<string> words;
    string word;
    while (stream >> word) {
        words.push_back(word);
    }
    return words;
}

// Cuts a list at the commas. Empty pieces are kept on purpose so "a.map,,b.map" can be reported.
static std::vector<string> splitOnCommas(const string& text) {
    std::vector<string> pieces;
    string piece;
    for (char letter : text) {
        if (letter == ',') {
            pieces.push_back(piece);
            piece.clear();
        } else {
            piece += letter;
        }
    }
    pieces.push_back(piece);
    return pieces;
}

// Lower case copy, so "Aggressive" and "aggressive" are both accepted
static string toLowerText(string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char letter) { return static_cast<char>(std::tolower(letter)); });
    return text;
}

// True for tokens that look like an option such as -M or -G
static bool isOptionToken(const string& token) {
    return token.size() == 2 && token[0] == '-' && std::isalpha(static_cast<unsigned char>(token[1]));
}

// Reads a whole positive number (digits only). Returns false for letters, signs, decimals or empty text.
static bool parseWholeNumber(const string& text, int& number) {
    if (text.empty() || text.size() > 6) {
        return false;
    }
    for (char letter : text) {
        if (!std::isdigit(static_cast<unsigned char>(letter))) {
            return false;
        }
    }
    number = std::stoi(text);
    return true;
}

// Returns the official spelling of a computer strategy, or "" if the name is not a known strategy
static string officialStrategyName(const string& name) {
    string lower = toLowerText(name);
    if (lower == "aggressive") {
        return "Aggressive";
    }
    if (lower == "benevolent") {
        return "Benevolent";
    }
    if (lower == "neutral") {
        return "Neutral";
    }
    if (lower == "cheater") {
        return "Cheater";
    }
    return "";
}

// Checks the -M value: 1 to 5 different map files that can be opened. Returns "" if fine, else the problem.
static string readMapList(const string& value, std::vector<string>& maps) {
    std::vector<string> pieces = splitOnCommas(value);
    if (pieces.size() > 5) {
        return "-M needs between 1 and 5 map files, but " + std::to_string(pieces.size()) + " were given.";
    }
    for (const string& piece : pieces) {
        if (piece.empty()) {
            return "-M has an empty map name. Separate the maps with commas and no spaces (-M a.map,b.map).";
        }
        if (std::find(maps.begin(), maps.end(), piece) != maps.end()) {
            return "-M lists the map '" + piece + "' more than once. The maps must be different.";
        }
        std::ifstream mapFile(piece);
        if (!mapFile.is_open()) {
            return "-M map file '" + piece + "' could not be opened.";
        }
        maps.push_back(piece);
    }
    return "";
}

// Checks the -P value: 2 to 4 different computer strategies, Human is refused. Returns "" if fine, else the problem.
static string readStrategyList(const string& value, std::vector<string>& strategies) {
    std::vector<string> pieces = splitOnCommas(value);
    if (pieces.size() < 2 || pieces.size() > 4) {
        return "-P needs between 2 and 4 strategies, but " + std::to_string(pieces.size()) + " were given.";
    }
    for (const string& piece : pieces) {
        if (toLowerText(piece) == "human") {
            return "-P cannot contain Human: a tournament runs without any user interaction.";
        }
        string official = officialStrategyName(piece);
        if (official.empty()) {
            return "-P has an unknown strategy '" + piece + "'. Use Aggressive, Benevolent, Neutral or Cheater.";
        }
        if (std::find(strategies.begin(), strategies.end(), official) != strategies.end()) {
            return "-P lists " + official + " more than once. The strategies must be different.";
        }
        strategies.push_back(official);
    }
    return "";
}

// Checks a number option (-G or -D) against its allowed range. Returns "" if fine, else the problem.
static string readBoundedNumber(const string& option, const string& value, int low, int high, int& number) {
    if (!parseWholeNumber(value, number)) {
        return option + " must be a whole number, but '" + value + "' was given.";
    }
    if (number < low || number > high) {
        return option + " must be between " + std::to_string(low) + " and " + std::to_string(high) +
               ", but " + std::to_string(number) + " was given.";
    }
    return "";
}

// Grading sheet 2.2.10: default constructor
TournamentConfig::TournamentConfig() {
    gamesPerMap = 0;
    maxTurns = 0;
}

// Constructor that stores a complete, already validated set of settings
TournamentConfig::TournamentConfig(const std::vector<string>& maps, const std::vector<string>& strategies,
                                   int games, int turns) {
    mapFiles = maps;
    strategyNames = strategies;
    gamesPerMap = games;
    maxTurns = turns;
}

// Copy constructor: the vectors hold plain strings, so copying them is a full deep copy
TournamentConfig::TournamentConfig(const TournamentConfig& other) {
    mapFiles = other.mapFiles;
    strategyNames = other.strategyNames;
    gamesPerMap = other.gamesPerMap;
    maxTurns = other.maxTurns;
}

// Assignment operator
TournamentConfig& TournamentConfig::operator=(const TournamentConfig& other) {
    if (this != &other) {
        mapFiles = other.mapFiles;
        strategyNames = other.strategyNames;
        gamesPerMap = other.gamesPerMap;
        maxTurns = other.maxTurns;
    }
    return *this;
}

// Destructor: only strings and numbers are held, nothing to delete by hand
TournamentConfig::~TournamentConfig() {
}

// Getter: the map files, in the order the user typed them
const std::vector<string>& TournamentConfig::getMapFiles() const {
    return mapFiles;
}

// Getter: the strategies, written in their official spelling
const std::vector<string>& TournamentConfig::getStrategyNames() const {
    return strategyNames;
}

// Getter: number of games played on each map
int TournamentConfig::getGamesPerMap() const {
    return gamesPerMap;
}

// Getter: number of turns after which a game is a draw
int TournamentConfig::getMaxTurns() const {
    return maxTurns;
}

// Builds the "Tournament mode:" header that starts the results report
string TournamentConfig::getSummary() const {
    std::ostringstream text;
    text << "Tournament mode:\n"
         << "M: " << joinWithCommas(mapFiles) << "\n"
         << "P: " << joinWithCommas(strategyNames) << "\n"
         << "G: " << gamesPerMap << "\n"
         << "D: " << maxTurns;
    return text.str();
}

// Grading sheet 2.2.10: stream insertion operator prints the settings
ostream& operator<<(ostream& out, const TournamentConfig& config) {
    out << config.getSummary();
    return out;
}

// Returns the settings of the last valid tournament command (nullptr if there was none yet)
const TournamentConfig* CommandProcessor::getTournamentConfig() const {
    return tournamentConfig;
}

// Grading sheet 2.2.2: reads "-M maps -P strategies -G games -D turns" (any order, each option exactly once).
// Any problem rejects the whole command and the reason is saved as its effect.
bool CommandProcessor::parseTournament(Command* command) {
    std::vector<string> words = splitWords(command->getArgument());
    std::vector<string> maps;
    std::vector<string> strategies;
    int games = 0;
    int turns = 0;
    bool seenMaps = false;
    bool seenStrategies = false;
    bool seenGames = false;
    bool seenTurns = false;
    string problem;

    size_t position = 0;
    while (problem.empty() && position < words.size()) {
        const string option = words[position];
        const bool knownOption = (option == "-M" || option == "-P" || option == "-G" || option == "-D");

        if (!knownOption) {
            problem = isOptionToken(option) ? "Unknown option '" + option + "'. Only -M, -P, -G and -D exist."
                                            : "Unexpected text '" + option + "'. Every value must follow its option.";
        }
        else if (position + 1 >= words.size() || isOptionToken(words[position + 1])) {
            problem = "Option " + option + " is missing its value.";
        }
        else {
            const string value = words[position + 1];
            if (option == "-M") {
                problem = seenMaps ? "-M was given more than once." : readMapList(value, maps);
                seenMaps = true;
            }
            else if (option == "-P") {
                problem = seenStrategies ? "-P was given more than once." : readStrategyList(value, strategies);
                seenStrategies = true;
            }
            else if (option == "-G") {
                problem = seenGames ? "-G was given more than once." : readBoundedNumber("-G", value, 1, 5, games);
                seenGames = true;
            }
            else {
                problem = seenTurns ? "-D was given more than once." : readBoundedNumber("-D", value, 10, 50, turns);
                seenTurns = true;
            }
        }
        position += 2;
    }

    if (problem.empty()) {
        if (!seenMaps) {
            problem = "-M <listofmapfiles> is missing.";
        }
        else if (!seenStrategies) {
            problem = "-P <listofplayerstrategies> is missing.";
        }
        else if (!seenGames) {
            problem = "-G <numberofgames> is missing.";
        }
        else if (!seenTurns) {
            problem = "-D <maxnumberofturns> is missing.";
        }
    }

    if (!problem.empty()) {
        command->saveEffect("Error: tournament command rejected. " + problem +
                            " Usage: tournament -M <map1,map2,...> -P <strategy1,strategy2,...> -G <1-5> -D <10-50>");
        return false;
    }

    delete tournamentConfig;
    tournamentConfig = new TournamentConfig(maps, strategies, games, turns);
    return true;
}

// =========================================================================
// FILE LINE READER
// 1.2.8 FileLineReader has a copy constructor, assignment operator and operator<<.
// =========================================================================

// Opens the file again and skips the lines that were already read
void FileLineReader::openAndSkipLines(int numberOfLines) {
    fileStream.close();
    fileStream.clear();
    fileStream.open(fileName);
    linesRead = 0;

    string line;
    while (linesRead < numberOfLines && std::getline(fileStream, line)) {
        linesRead++;
    }
}

// Constructor: opens the file that the commands will be read from
FileLineReader::FileLineReader(const string& fileName) {
    this->fileName = fileName;
    linesRead = 0;
    fileStream.open(fileName);
}

// An ifstream cannot be copied, so the copy opens the same file at the same position
FileLineReader::FileLineReader(const FileLineReader& other) {
    fileName = other.fileName;
    linesRead = 0;
    openAndSkipLines(other.linesRead);
}

// Assignment operator: reopens the same file at the same position as the other reader
FileLineReader& FileLineReader::operator=(const FileLineReader& other) {
    if (this != &other) {
        fileName = other.fileName;
        openAndSkipLines(other.linesRead);
    }
    return *this;
}

// Destructor: closes the file
FileLineReader::~FileLineReader() {
    fileStream.close();
}

// Returns true if the file was opened successfully
bool FileLineReader::isOpen() const {
    return fileStream.is_open();
}

// 1.2.3 Reads the next non-empty line of the file (used by the adapter).
string FileLineReader::readLineFromFile() {
    string line;
    while (std::getline(fileStream, line)) {
        linesRead++;
        line = trimText(line);
        if (!line.empty()) {
            return line;
        }
    }
    return "";
}

// Stream insertion operator: prints the file name and the number of lines read
ostream& operator<<(ostream& out, const FileLineReader& reader) {
    out << "FileLineReader [file: " << reader.fileName << ", lines read: " << reader.linesRead << "]";
    return out;
}

// =========================================================================
// FILE COMMAND PROCESSOR ADAPTER
// 1.2.8 The adapter has a copy constructor, assignment operator and operator<<.
// =========================================================================

// Constructor: creates the FileLineReader used to read the commands from the file
FileCommandProcessorAdapter::FileCommandProcessorAdapter(const string& fileName) : CommandProcessor() {
    fileLineReader = new FileLineReader(fileName);
}

// Copy constructor: copies the commands (base class) and makes a new FileLineReader
FileCommandProcessorAdapter::FileCommandProcessorAdapter(const FileCommandProcessorAdapter& other)
    : CommandProcessor(other) {
    fileLineReader = new FileLineReader(*other.fileLineReader);
}

// Assignment operator: copies the commands (base class) and the FileLineReader
FileCommandProcessorAdapter& FileCommandProcessorAdapter::operator=(const FileCommandProcessorAdapter& other) {
    if (this != &other) {
        CommandProcessor::operator=(other);
        *fileLineReader = *other.fileLineReader;
    }
    return *this;
}

// 1.2.9 No memory leaks: the adapter deletes its FileLineReader.
FileCommandProcessorAdapter::~FileCommandProcessorAdapter() {
    delete fileLineReader;
    fileLineReader = nullptr;
}

// 1.2.3 Replaces the console reading of the base class by reading the commands from the file
string FileCommandProcessorAdapter::readCommand() {
    return fileLineReader->readLineFromFile();
}

// Returns true if the command file was opened successfully
bool FileCommandProcessorAdapter::isFileOpen() const {
    return fileLineReader->isOpen();
}

// Stream insertion operator: prints the file reader and all the saved commands
ostream& operator<<(ostream& out, const FileCommandProcessorAdapter& adapter) {
    out << "FileCommandProcessorAdapter using " << *adapter.fileLineReader << endl;
    out << static_cast<const CommandProcessor&>(adapter);
    return out;
}

}