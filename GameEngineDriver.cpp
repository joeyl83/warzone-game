#include "GameEngine.h"
#include "CommandProcessing.h"
#include <iostream>
#include <string>

using std::cout;
using std::endl;
using std::string;

using namespace Warzone;

// Run the following commands to run:
// g++ -std=c++17 GameEngineDriver.cpp GameEngine.cpp CommandProcessing.cpp LoggingObserver.cpp Map.cpp Player.cpp Orders.cpp Cards.cpp -o GameEngineDriver
// ./GameEngineDriver -console
// ./GameEngineDriver -file commands.txt
// g++ -std=c++17 GameEngineDriver.cpp GameEngine.cpp CommandProcessing.cpp LoggingObserver.cpp Map.cpp Player.cpp Orders.cpp Cards.cpp -o GameEngineDriver && ./GameEngineDriver -file commands.txt


int main(int argc, char* argv[]) {
    cout << "=== Warzone Game Engine Driver ===" << endl;

    CommandProcessor* processor = nullptr;
    string option = (argc > 1) ? argv[1] : "-console";

    if (option == "-console") {
        processor = new CommandProcessor();
        cout << "Reading commands from the console." << endl;
    }
    else if (option == "-file" && argc > 2) {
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
        cout << "Usage: GameEngineDriver -console | -file <filename>" << endl;
        return 1;
    }

    cout << "Type commands to navigate the game states." << endl;
    cout << "Command list: loadmap, validatemap, addplayer, assigncountries, issueorder, endissueorders, execorder, "
            "endexecorder, win, end" << endl;
    cout << "Type 'quit' at any time to exit." << endl;
    cout << endl;

    GameEngine* engine = new GameEngine();
    engine->setIsRunning(true);

    cout << *engine << endl;

    cout << "Running Game Engine..." << endl;

    while (engine->getIsRunning()) {
        Command* cmd = processor->getCommand();
        if (cmd == nullptr) {
            cout << "No more commands to read." << endl;
            break;
        }
        string commandText = cmd->getCommandText();
        cout << "Executing command: " << commandText << endl;
        engine->processCommand(commandText);
    }

    cout << "Engine terminated" << endl;

    delete engine;
    engine = nullptr;

    delete processor;
    processor = nullptr;

    return 0;
}
