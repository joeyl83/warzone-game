// Driver for Assignment 3 tournament mode
// Shows that a tournament command read by a CommandProcessor (here from a file, through the
// FileCommandProcessorAdapter) is validated, rejected when invalid, and executed by the GameEngine, which plays
// all the games without any user interaction and writes the results to gamelog.txt.
//
// Build: g++ -std=c++17 A3TournamentDriver.cpp GameEngine.cpp CommandProcessing.cpp Map.cpp Player.cpp
//        PlayerStrategies.cpp Orders.cpp Cards.cpp LoggingObserver.cpp -o A3TournamentDriver
// Execute: ./A3TournamentDriver                  (commands from a script file written by the driver)
//          ./A3TournamentDriver -console         (type the tournament commands yourself)

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

#include "CommandProcessing.h"
#include "GameEngine.h"

using namespace Warzone;

using std::string;
using std::ofstream;
using std::ifstream;
using std::remove;
using std::endl;
using std::cout;
using std::getline;

// Writes the commands of the demo: invalid tournament commands first, then valid ones
static string writeScript() {
    const string fileName = "tournament_commands.txt";
    ofstream script(fileName);
    script << "tournament -M canada.map -P Human,Aggressive -G 1 -D 10\n";          // Human is not allowed
    script << "tournament -M canada.map -P Aggressive -G 1 -D 10\n";                // 1 strategy only
    script << "tournament -M canada.map -P Aggressive,Cheater -G 6 -D 10\n";        // 6 games
    script << "tournament -M canada.map -P Aggressive,Cheater -G 1 -D 99\n";        // 99 turns
    script << "tournament -M nothere.map -P Aggressive,Cheater -G 1 -D 10\n";       // missing map file
    script << "tournament -M canada.map -P Aggressive,Cheater\n";                   // missing options
    script << "tournament -M canada.map,part3_demo.map -P Aggressive,Benevolent,Neutral,Cheater -G 3 -D 20\n";
    script << "tournament -M part3_demo.map -P Aggressive,Neutral -G 2 -D 10\n";
    return fileName;
}

int main(int argc, char* argv[]) {
    remove("gamelog.txt");

    GameEngine engine;

    if (argc > 1 && string(argv[1]) == "-console") {
        engine.run();
    } else {
        FileCommandProcessorAdapter fileProcessor(writeScript());
        engine.run(fileProcessor);
    }

    cout << endl << "===== gamelog.txt =====" << endl;
    ifstream log("gamelog.txt");
    string line;
    while (getline(log, line)) {
        cout << line << endl;
    }
    return 0;
}