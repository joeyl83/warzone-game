
#include "LoggingObserver.h"
#include "CommandProcessing.h"
#include "GameEngine.h"
#include "Orders.h"
#include "Player.h"
#include <iostream>

int main() {

    // Create one LogObserver
    LogObserver logger;

    // Create the objects to be observed
    Warzone::CommandProcessor processor;
    Warzone::GameEngine engine;
    Warzone::OrdersList ordersList;

    // Attach the observer
    processor.attach(&logger);
    engine.attach(&logger);
    ordersList.attach(&logger);

    // TEST 1: CommandProcessor logging
    std::cout << "Enter a command: ";
    Warzone::Command* command = processor.getCommand();

    // TEST 2: Command effect logging
    if (command != nullptr) {
        command->attach(&logger);
        command->saveEffect("Test effect: Command received");
    }

    // TEST 3: OrdersList logging
    Warzone::Player player1("Alice");
    Warzone::Player player2("Bob");

    Warzone::Negotiate* order = new Warzone::Negotiate();

    order->setContext(&player1, nullptr, nullptr, 0, &player2);
    order->attach(&logger);

    ordersList.addOrder(order);

    // TEST 4: Order execution logging
    engine.executeOrder(order);

    // TEST 5: GameEngine state logging
    engine.changeState(new Warzone::MapLoadedState());
    engine.changeState(new Warzone::MapValidatedState());
    engine.changeState(new Warzone::PlayersAddedState());

    std::cout << "\nAll logging tests finished!" << std::endl;
    std::cout << "Check gamelog.txt" << std::endl;

    return 0;
}
