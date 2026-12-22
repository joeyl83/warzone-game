#include "GameEngine.h"
#include <iostream>

using std::cout;
using std::endl;

/* For copying purposes
loadmap copycanada.map
validatemap
addplayer
gamestart
*/

using namespace Warzone;

// Run the following commands to run:
// build everything
// g++ -std=c++17 GameEngineA2Driver.cpp GameEngine.cpp Map.cpp Player.cpp Orders.cpp Cards.cpp LoggingObserver.cpp CommandProcessing.cpp -o GameEngineDriver
    // ./GameEngineDriver < GEstart.txt
    // OR ON VSCODE TERMINAL   Get-Content GEstart.txt | ./GameEngineDriver.exe

int main() {
    cout << "=== Warzone Game Engine Driver ===" << endl;
    cout << "Type commands to navigate the game states." << endl;
    cout << "Command list: loadmap, validatemap, addplayer, assigncountries, issueorder, endissueorders, execorder, "
            "endexecorder, win, end" << endl;
    cout << "Type 'quit' at any time to exit." << endl;
    cout << endl;

    GameEngine* engine = new GameEngine();

    cout << *engine << endl;

    cout << "Running Game Engine..." << endl;

    engine->run();

    cout << "Engine terminated" << endl;

    delete engine;
    engine = nullptr;

    return 0;
}