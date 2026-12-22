// Header Guards for PLAYER_H
#ifndef PLAYER_H
#define PLAYER_H

#include <iostream>
#include <string>
#include <vector>
#include <map>

using std::map;

namespace Warzone {

// Forward declarations for Territory, Hand, OrdersList and Order
class Territory;
class Hand;
class OrdersList;
class Order;
class Card;
class Deck;
class PlayerStrategy; // A3 Forward declaration 

// Player only contains declarations of the Player
class Player{
    friend class GameEngine;
private:
    // Player has a name, Collection of territories, Hand of Cards and List of Orders
    std:: string name;
    std:: vector <Territory*> territories;
    Hand* hand;
    OrdersList* ordersList;
    PlayerStrategy* strategy; // A3 Declaring strategy

    // Game play state used by the main game loop
    int reinforcementPool;      // Armies waiting to be deployed
    bool playerConqueredTurn;     // Set when the player conquers a territory (earns one card at the end of the turn)
    Deck* deck;                 // Non-owning pointer to the game deck, used to play cards

    std::vector<Player*> negotiatedPlayers; // Tracks the Players that negotiate peace with each other

public:
    //Building the constructors (constructor overloading)
    Player();
    Player(const std::string& name);

    // Copy constructor
    Player(const Player& other);

    // Assignment operator
    Player& operator=(const Player& other);

    // Destructor
    ~Player();

    //Required methods toDefend() and toAttack()
    
    // toDefend() will return a list of territories that are to be defended
    std::vector<Territory*> toDefend();
    // toAttack() will return a list of territories that are to be attacked
    std::vector<Territory*> toAttack();

    // Adds an already existing Order to the player's OrdersList
    void issueOrder(Order* order);

    // Creates a new order by type and adds it to the player's OrderList 
    void issueOrder(const std::string& type);


    bool issueOrder();

    // Called by the game engine at the start of each issuing phase (A3 keeps this API)
    void resetIssuingState();

    // Useful helper methods
    void addTerritory(Territory* territory); // Adds territory
    void clearTerritories();                 // Empties the territory list (the map stays the owner of the territories)

    void setDeck(Deck* newDeck);
    Deck* getDeck() const; // A3 Adding the deck

    std::string getName() const;
    std::vector<Territory*> getTerritories() const;
    Hand* getHand() const;
    OrdersList* getOrdersList() const;

    // Stream insertion
    // Friend operator that outputs a Player object to the console
    friend std::ostream& operator<<(std::ostream& out, const Player& player);

    // Updated code for A2----------------------------------------------
    
    // Remmoving the Territory from a player's list of owned territories
    void removeTerritory(Territory* territory);

    // Reinforcement tracking
    void setReinforcementPool(int amount);  // Setting the pool amount
    void addReinforcements(int amount); // Adding the armies for reinforcments
    int getReinforcementPool() const; // Getting the returning armies
    bool reserveReinforcements(int amount); // Checks availablity and deducts, checks if the player has enoguh armies to deploy

    // Diplomacy
    void addNegotiation(Player* other); // Stores the other player in negotiatedPalyers
    bool hasNegotiatedWith(const Player* other) const; // Checks whether a peace exists between Players
    void clearNegotiations(); // Clears any negotations record when the turn ends

    // Conquest rewards
    void markConquest(); // Marks if the play successfully conquered a territory
    bool hasConqueredThisTurn() const; // Checks if this player has conquered this turn
    void setConqueredThisTurn(bool value);
    void resetTurnFlags(); // Resetting the conquest flag and clears tempoeraily the diplomacy records

    // Updated code for A3 ------------------
    void setStrategy(PlayerStrategy* newStrategy);
    PlayerStrategy* getStrategy() const;

};

}

#endif
