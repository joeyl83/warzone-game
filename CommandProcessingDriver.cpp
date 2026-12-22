#include <iostream>
#include <string>
#include "CommandProcessing.h"

using std::cout;
using std::endl;
using std::string;

using namespace Warzone;

// To run:
// g++ -std=c++17 -Wall -Wextra CommandProcessing.cpp CommandProcessingDriver.cpp LoggingObserver.cpp -o CommandProcessingDriver && ./CommandProcessingDriver -console
// g++ -std=c++17 -Wall -Wextra CommandProcessing.cpp CommandProcessingDriver.cpp  LoggingObserver.cpp -o CommandProcessingDriver && ./CommandProcessingDriver -file commands.txt
// Order of commands: loadmap canada.map
//validatemap
//addplayer Elsana
//addplayer Joey
//gamestart
//win
//quit
// ./CommandProcessingDriver -console
// ./CommandProcessingDriver -file commands.txt

// Describes what a valid command does (the real actions will be done by the GameEngine in Part 2)
string describeEffect(Command* command) {
    string name = command->getName();
    if (name == "loadmap") {
        return "Map file '" + command->getArgument() + "' is loaded.";
    }
    if (name == "validatemap") {
        return "The map is validated.";
    }
    if (name == "addplayer") {
        return "Player '" + command->getArgument() + "' is added to the game.";
    }
    if (name == "gamestart") {
        return "The game starts and moves to the play phase.";
    }
    if (name == "replay") {
        return "A new game is started.";
    }
    if (name == "tournament") {
        return "Tournament settings are valid; the GameEngine will play the tournament.";
    }

    return "The application exits.";
}

// 1.4.1 The driver is written to run without crashing (it was tested with the address sanitizer).
int main(int argc, char* argv[]) {
    cout << "=== Command Processor Driver ===" << endl;

    CommandProcessor* processor = nullptr;

    // 1.2.1 Command line option: -console or -file <filename> chooses where the commands come from
    string option = (argc > 1) ? argv[1] : "-console";

    if (option == "-console") {
        // 1.2.10 Commands are read from the console using the CommandProcessor class
        processor = new CommandProcessor();
        cout << "Reading commands from the console." << endl;
    }
    else if (option == "-file" && argc > 2) {
        // 1.2.11 Commands are read from a saved text file using the FileCommandProcessorAdapter class
        FileCommandProcessorAdapter* fileProcessor = new FileCommandProcessorAdapter(argv[2]);
        if (!fileProcessor->isFileOpen()) {
            cout << "Could not open the file " << argv[2] << endl;
            delete fileProcessor;
            fileProcessor = nullptr;
            return 1;
        }
        processor = fileProcessor;
        cout << "Reading commands from the file " << argv[2] << "." << endl;
    }
    else {
        cout << "Usage: CommandProcessingDriver -console | -file <filename>" << endl;
        return 1;
    }

    cout << "Commands: loadmap <mapfile>, validatemap, addplayer <playername>, gamestart, replay, quit" << endl;
    cout << "Demo only: after gamestart (state: assignreinforcement), type 'win' to simulate a game win." << endl;
    cout << "Example: loadmap mapfile -> validatemap -> addplayer Alice -> gamestart -> win -> replay." << endl;
    cout << "At the win state, use quit instead of replay to exit." << endl << endl;

    string currentState = "start";
    bool running = true;

    while (running) {
        cout << "[state: " << currentState << "] ";
        // 1.3.3 getCommand() reads the next command and saves it in the processor
        Command* command = processor->getCommand();

        if (command == nullptr) {
            cout << "No more commands to read." << endl;
            break;
        }
        cout << command->getCommandText() << endl;

        // "win" is triggered by the game, not by the user, so it is only simulated here
        if (command->getName() == "win" && currentState == "assignreinforcement") {
            command->saveEffect("Game-triggered event (simulated): the game moves to state 'win'.");
            currentState = "win";
        }
        // 1.2.12 Invalid commands are rejected (the error is saved as the effect),
        // valid commands change the state and save their effect
        else if (processor->validate(command, currentState)) {
            currentState = processor->getNextState(command->getName());
            command->saveEffect(describeEffect(command) + " New state: " + currentState);
            if (currentState == "exit") {
                running = false;
            }
        }

        cout << "   -> " << command->getEffect() << endl;
    }

    cout << endl << "=== All the commands that were read ===" << endl;
    // 1.2.4 Prints the list of commands saved in the command processor
    cout << *processor << endl;

    // 1.2.9 Deleting the processor deletes all its commands (no leaks)
    delete processor;
    processor = nullptr;

    cout << "Driver finished." << endl;
    return 0;
}