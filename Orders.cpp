#include "Orders.h"
#include "Player.h"
#include "Map.h"
#include "PlayerStrategies.h"
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <ctime>


namespace Warzone {

// GENERIC ORDER-----------------------------------
// Default constructor
Order::Order(){
    description="";
    effect="";
    executed=false;
    issuer = nullptr;
    sourceTerritory = nullptr;
    targetTerritory = nullptr;
    targetPlayer = nullptr;
    armies = 0;
    //A2
    neutralPlayer = nullptr;
}

// Copy constructor
Order::Order(const Order& order1){
    description = order1.description;
    effect = order1.effect;
    executed = order1.executed;
    issuer = order1.issuer;
    sourceTerritory = order1.sourceTerritory;
    targetTerritory = order1.targetTerritory;
    targetPlayer = order1.targetPlayer;
    armies = order1.armies;
    //A2
    neutralPlayer = order1.neutralPlayer;
}

// Assignment operator
Order& Order::operator=(const Order& other){

    if (this != &other){
        description=other.description;
        effect=other.effect;
        executed=other.executed;
        issuer = other.issuer;
        sourceTerritory = other.sourceTerritory;
        targetTerritory = other.targetTerritory;
        targetPlayer = other.targetPlayer;
        armies = other.armies;
        //
        neutralPlayer =  other.neutralPlayer;
    }

    return *this;
}

// Attach non-owning gameplay context to this order before validate/execute.
void Order::setContext(Player* who, Territory* source, Territory* target,
                       int armyCount, Player* otherPlayer) {
    issuer = who;
    sourceTerritory = source;
    targetTerritory = target;
    armies = armyCount;
    targetPlayer = otherPlayer;
}

// Check directional adjacency, using the map's territory pointers.
static bool areAdjacent(const Territory* from, const Territory* to) {
    if (from == nullptr || to == nullptr) return false;
    for (int i = 0; i < from->territoryBordersCount; ++i) {
        if (from->territoryBordersArray[i] == to) return true;
    }
    return false;
}

// Assignment 2: Transfering Ownership of a territory form one player to another
static void transferOwnership(
    Territory* territory,
    Player* newOwner
) {
    if (territory == nullptr || newOwner == nullptr) {
        return;
    }

    Player* oldOwner = territory->territoryPlayer;

    if (oldOwner == newOwner) {
        return;
    }

    if (oldOwner != nullptr) {
        oldOwner->removeTerritory(territory);
    }

    territory->territoryUpdatePlayer(newOwner);

    newOwner->addTerritory(territory);
}

// Deconstructor
Order::~Order(){
}
//int to string function
 std::string Order::stringToLog() {
    return "Order: " + description + " | Effect: " + effect;
}

// A2: Optional since these functions are virtual now, however can keep
bool Order::validate(){
    return false;
}

void Order::execute(){
    if(!validate())
    {
        std::cout<<"The order was not valid not it was not executed." <<std::endl;
        return;
    }

    executed = true;
    effect = "Generic order executed";

    std::cout << effect << std::endl;
}


// toString in C++ / Stream insertion Operator
std::ostream& operator<<(std::ostream& out, const Order& order) {
    out << "Order: " << order.description;

    if (order.executed) {
        out << "\nEffect: " << order.effect;
    }

    return out;
}


// Specific ORDERS LIST-----------------------------------
// ================= DEPLOY =================

// Default constructor
Deploy::Deploy(){
    description="Deploy armies to a territory";
    effect="";
    executed=false;
}

// Deploy deconstructor
Deploy::~Deploy(){
}

// All of the subclasses are inherit from Order, we can use a simpler version
// of the copy constructors

// Copy Constructor
Deploy::Deploy(const Deploy& other): Order(other){}


// Assignment operator
Deploy& Deploy::operator=(const Deploy& other){

    // Inheritance
    if(this != &other){
    Order::operator=(other);
    }

     return *this;
}


// Updates being made for A2-------------------------------------
// Validate

// Validate return a bool if ever the issuer and targetTerritory is not empty
bool Deploy::validate(){
    return issuer != nullptr && targetTerritory != nullptr &&
           targetTerritory->territoryPlayer == issuer && armies > 0;
}


// Once validate has been passed, we execute the Deploy order
void Deploy::execute(){

    if(!validate())
    {
        executed = false;
        effect = "The Deploy order was not valid and it was not executed." ;
        std::cout<< effect <<std::endl ;
        notify(this);
        return;
    }

    // targetTerritory is a pointer to a Territory object
    // Invokes a method from the Territory object
    targetTerritory->territoryIncreaseTroops(armies);

    // Setting true to the order that it was done and printing order done
    executed = true;
    effect = std::to_string(armies) + " armies deployed to " + targetTerritory->territoryName;

    std::cout << effect << "\n";
    notify(this);
}

// Added these to deploy
// Deep copy helper
Order* Deploy:: clone() const{

    return new Deploy(*this);
}

// toString in C++ / Stream insertion operator
std::ostream& operator<<(std::ostream& out, const Deploy& order){

    return out << static_cast<const Order&>(order);
}


// ================= ADVANCE =================

// Default constructor
Advance::Advance(){
    description="Advance armies from one territory to another";
    effect="";
    executed=false;
}

// Copy constructor
Advance::Advance(const Advance& other): Order(other){}


// Assignment operator
Advance& Advance::operator=(const Advance& other){

    // Inheritance
    if(this != &other){
    Order::operator=(other);
    }
    return *this;
}

// Destructor
Advance:: ~Advance(){}

bool Advance::validate(){

    // Adjusted for A2
    if (issuer == nullptr ||
        sourceTerritory == nullptr ||
        targetTerritory == nullptr ||
        sourceTerritory == targetTerritory){
            return false;
        }

    if (sourceTerritory -> territoryPlayer !=issuer){
        return false;
    }

    if (armies <= 0 || sourceTerritory->territoryTroopsCount <= armies){
        return false;
    }

    if (!areAdjacent(sourceTerritory, targetTerritory)){
        return false;
    }

    Player* defender = targetTerritory ->territoryPlayer;

    if (defender != nullptr &&
        defender != issuer &&
        issuer -> hasNegotiatedWith(defender)){
            return false;
    }

    // A3: Prevent Benevolent from attacking territories
    // whose ownership changed after issuing an Advance order.
    if (dynamic_cast<BenevolentPlayerStrategy*>(
            issuer->getStrategy()) != nullptr &&
        defender != issuer) {
        return false;
    }

    return true;

}

void Advance::execute(){

    if(!validate()){
        executed = false;
        effect = "The Advance order was not valid and it was not executed.";
        std::cout<< effect << std::endl;
        notify(this);
        return;
    }

    // Removing armies from the source territory
    sourceTerritory ->territoryDecreaseTroops(armies);

    // First case: Moving the armies without fighting (Territory to another Territory)
    if (targetTerritory ->territoryPlayer == issuer) {
        targetTerritory->territoryIncreaseTroops (armies);

        executed = true;
        effect = std::to_string(armies) + " armies moved from " + sourceTerritory-> territoryName + " to " + targetTerritory-> territoryName;
        std::cout<<effect<< std::endl;
        notify(this);
        return;
    }

    // Second case: Attacking an enemy territory and scenario

    Player* defender = targetTerritory->territoryPlayer;

    if (defender != nullptr && defender->getStrategy() != nullptr) {
        std::string strategyName = defender->getStrategy()->getName();

        if (strategyName == "Neutral") {
            defender->setStrategy(new AggressivePlayerStrategy());
        }
    }

    int attackingArmies = armies; // Current players attacking armies
    int defendingArmies = targetTerritory->territoryTroopsCount;   // target player's armies/defending armies

    // Fighting until one side has no armies left

    while (attackingArmies >  0 && defendingArmies >0){

        int attackerKills = 0;
        int defenderKills = 0;

        // Each attacking army has a 60% chance of killing
        for (int i =0; i <attackingArmies; i++){
            if (rand() % 100 <60){
                attackerKills ++;
            }
        }

        // Each defending army has 70% chance of killing
        for (int i =0; i <defendingArmies; i++){
            if (rand() % 100 <70){
                defenderKills ++;
            }
        }

        // Applying casualties
        defendingArmies = std::max(0, defendingArmies - attackerKills);
        attackingArmies = std::max(0, attackingArmies - defenderKills);

    }
    // Added these
    executed = true;

    if (defendingArmies == 0 && attackingArmies > 0){
        //Attacker wins and captures the territory
        transferOwnership (targetTerritory, issuer);

        targetTerritory -> territoryTroopsCount = attackingArmies;

        issuer -> markConquest();

        effect = "Territory conquered " + targetTerritory->territoryName + ". Surviving armies: " + std::to_string(attackingArmies);
    }

    else {
        // Defender keeps ownership of territory
        targetTerritory -> territoryTroopsCount = defendingArmies;
        effect = "Attack failed against: " + targetTerritory->territoryName + ". Defending armies remaining: " +std::to_string(defendingArmies);
    }

    std::cout << effect << std::endl;
    notify(this);
}


// Added these
// Deep copy helper
Order* Advance::clone() const{

    return new Advance(*this);
}


// Stream insertion
std::ostream& operator<<(std::ostream& out, const Advance& order){

    return out << static_cast<const Order&>(order);
}

// ================= BOMB =================

// Default constructor
Bomb::Bomb(){
    description="Bomb an enemy territory";
    effect="";
    executed=false;
}

// Copy constructor
Bomb::Bomb(const Bomb& other): Order(other){}

// Assignment operator
Bomb& Bomb::operator=(const Bomb& other){

    // Inheritance
    if(this != &other){
    Order::operator=(other);
    }
    return *this;
}


// Destructor
Bomb::~Bomb(){}


bool Bomb::validate(){
    if (issuer == nullptr ||
        targetTerritory == nullptr ||
        targetTerritory->territoryPlayer == nullptr ||
        targetTerritory->territoryPlayer == issuer){
        return false;
    }

    // Creating defender that points to the player that has the targeted bombed territory
    Player* defender = targetTerritory->territoryPlayer;

    // Checking if the player being bombed with in diplomacy, then it cannot be bombed
    if (issuer -> hasNegotiatedWith(defender)){
        return false;
    }

    // Checks if the territory being bombed is adjacent to the issuer's territory
    for (Territory* owned : issuer->getTerritories()) {
        if (owned != nullptr &&
            owned->territoryPlayer == issuer &&
            areAdjacent(owned, targetTerritory))
            return true;
    }
    return false;
}

void Bomb::execute(){

    if(!validate()){

        executed = false;
        effect = "The Bomb order was not valid and it was not executed.";
        std::cout<< effect <<std::endl;
        notify(this);
        return;
    }

    //changing game strategies after being bombed from neutral to aggressive
    Player* defender = targetTerritory->territoryPlayer;

    if (defender != nullptr && defender->getStrategy() != nullptr) {
        std::string strategyName = defender->getStrategy()->getName();

        if (strategyName == "Neutral") {
            defender->setStrategy(new AggressivePlayerStrategy());
        }
    }
    // Getting the number of armies before getting bombed
    int before = targetTerritory -> territoryTroopsCount;

    // Killing  half of the enemies in that territory, rounding down
    int remaining = before /2;

    // Switching the current Troops counted with the remaining armies
    targetTerritory->territoryTroopsCount = remaining;

    executed = true;

    effect = targetTerritory ->territoryName + " bombed " + std::to_string(before) + " -> " +std::to_string(remaining) + " armies";
    std::cout << effect << std::endl;
    notify(this);
}


// Deep copy helper
Order* Bomb::clone() const{

    return new Bomb(*this);
}


// Stream insertion
std::ostream& operator<<(std::ostream& out, const Bomb& order){

    return out << static_cast<const Order&>(order);
}


// ================= BLOCKADE =================

// Default constructor
Blockade::Blockade(){
    description="Blockade a territory";
    effect="";
    executed=false;
}

// Copy constructor
Blockade::Blockade(const Blockade& other): Order(other){}


// Assignment operator
Blockade& Blockade::operator=(const Blockade& other){

    // Inheritance
    if(this != &other){
    Order::operator=(other);
    }
    return *this;
}

// Destructor
Blockade::~Blockade(){}

bool Blockade::validate(){
    return issuer != nullptr &&
        targetTerritory != nullptr &&
        targetTerritory->territoryPlayer == issuer &&
        neutralPlayer != nullptr &&
        neutralPlayer != issuer;
}

void Blockade::execute(){
    if(!validate()){
        executed = false;
        effect= "The Blockade order was not valid and it was not executed.";
        std::cout<< effect <<std::endl;
        notify(this);
        return;
    }

    // Getting the number of armies before
    int before = targetTerritory -> territoryTroopsCount;

    // Adding those new armies to that territory ( doubling is implicit here)
    targetTerritory ->territoryIncreaseTroops (before);

    //Transferring ownership to neutral player
    transferOwnership(targetTerritory, neutralPlayer);

    executed = true;

    effect = targetTerritory -> territoryName + " blockaded: " + std::to_string(before) + " -> " + std::to_string(targetTerritory->territoryTroopsCount) + " armies. New owner: Neutral";
    std::cout << effect << std::endl;
    notify(this);
}


// Deep copy helper
Order* Blockade::clone() const{

    return new Blockade(*this);
}


// Stream insertion
std::ostream& operator<<(std::ostream& out, const Blockade& order){

    return out << static_cast<const Order&>(order);
}


// ================= AIRLIFT =================

// Default constructor
Airlift::Airlift(){
    description="Airlift armies between territories";
    effect="";
    executed=false;
}

// Copy constructor
Airlift::Airlift(const Airlift& other): Order(other){}


// Assignment defining function
Airlift& Airlift::operator=(const Airlift& other){

    // Inheritance
    if(this != &other){
    Order::operator=(other);
    }
    return *this;
}

// Destructor
Airlift::~Airlift(){}


// Update on A2----------------------------------------------------------
// Needs to verify if the issuer player can actually airlift some armies from their current territory to another of their own
// It does not need to be adjacent
bool Airlift::validate() {
    return issuer != nullptr &&
           sourceTerritory != nullptr &&
           targetTerritory != nullptr &&
           sourceTerritory != targetTerritory &&
           sourceTerritory->territoryPlayer == issuer &&
           targetTerritory->territoryPlayer == issuer &&
           armies > 0 &&
           sourceTerritory->territoryTroopsCount > armies;
}


void Airlift::execute(){

    if(!validate()){
        executed = false;
        effect = "The Airlift order was not valid and it was not executed.";
        std::cout<< effect << std::endl;
        notify(this);
        return;
    }

    // If Airlift order is valid, then we decrease form source Territory and increase to target territory
    sourceTerritory -> territoryDecreaseTroops(armies);
    targetTerritory -> territoryIncreaseTroops(armies);

    // Added these
    executed = true;
    effect = std::to_string(armies) + " armies airlifted from " + sourceTerritory->territoryName + "to " + targetTerritory->territoryName;
    std::cout << effect << std::endl;
    notify(this);
}

// Deep copy helper
Order* Airlift::clone() const{

    return new Airlift(*this);
}


// Stream insertion
std::ostream& operator<<(std::ostream& out, const Airlift& order){

    return out << static_cast<const Order&>(order);
}

// ================= NEGOTIATE =================

// Default constructor
Negotiate::Negotiate(){
    description="Negotiate peace with another player";
    effect="";
    executed=false;
}

// Copy constructor
Negotiate::Negotiate(const Negotiate& other): Order(other){}


// Assignment operator
Negotiate& Negotiate::operator=(const Negotiate& other){

    // Inheritance
    if(this != &other){
    Order::operator=(other);
    }

    return *this;
}

// Destructor
Negotiate::~Negotiate(){}

bool Negotiate::validate(){

    return issuer != nullptr &&
    targetPlayer != nullptr &&
    issuer != targetPlayer;
}

void Negotiate::execute(){

    if(!validate()){
        executed = false;
        effect = "The Negotiate order was not valid and it was not executed.";
        std::cout<< effect << std::endl;
        notify(this);
        return;
    }

    // Diplomacy needs to work in both directions
    issuer->addNegotiation(targetPlayer);
    targetPlayer->addNegotiation(issuer);
    executed = true;

    effect = issuer->getName() + " negotiated peace with " + targetPlayer->getName();

    std::cout << effect << std::endl;
    notify(this);

}

// Deep copy helper
Order* Negotiate::clone() const{

    return new Negotiate(*this);
}


// Stream insertion
std::ostream& operator<<(std::ostream& out, const Negotiate& order){

    return out << static_cast<const Order&>(order);
}


// ==============ORDERLIST===============

OrdersList::OrdersList(){orders = std::vector<Order*>();}


// Copy constructor
OrdersList::OrdersList(const OrdersList& other){

    /*
        Deep copy each Order.

        We do NOT simply copy the pointers because then
        both OrdersLists would point to the same Orders.
    */

    for(Order* order : other.orders){

        if(order != nullptr){

            orders.push_back(order->clone());
        }
    }
}


// Deconstructor MODIFIED**
OrdersList::~OrdersList(){
// The OrderList owns the ORders that are added to it
// We must delete them when the Orderlist is destroyed also

for (Order* order: orders){
    delete order;
}

orders.clear();
}



// Assignment operator
OrdersList& OrdersList::operator=(const OrdersList& other){

    if(this != &other){

        // Delete existing Orders first
        for(Order* order : orders){

            delete order;
        }

        orders.clear();


        // Deep copy Orders from other list
        for(Order* order : other.orders){

            if(order != nullptr){

                orders.push_back(order->clone());
            }
        }
    }

    return *this;
}

// Adding an order (FIXED)
void OrdersList::addOrder(Order* order){
    if (order != nullptr &&
        std::find(orders.begin(), orders.end(), order) == orders.end()){
        orders.push_back(order);
        notify(this);
    }

}
//int o string function
std::string OrdersList::stringToLog() {
    if (orders.empty()) {
        return "OrdersList is empty";
    }

    return "Order added: " + orders.back()->stringToLog();
}

// Removing an order (FIXED)
void OrdersList::remove(int index){
    if(index < 0 || index >= static_cast<int>(orders.size())){
        std::cout << "Invalid index." <<std::endl;
        return;
}

// Since Orderlist owns this Order, delete the object ebfore removing its pointer
delete orders [index];

orders.erase(orders.begin() + index);
}


// Move an order (FIXED)
void OrdersList::move(int fromIndex, int toIndex){

    if(fromIndex < 0 || fromIndex >= static_cast<int>(orders.size()) ||
       toIndex < 0 || toIndex >= static_cast<int>(orders.size())){
        std::cout << "Invalid index." <<std::endl;
        return;
    }

    //Fixed here
    // Nothing needs to happen
    if (fromIndex == toIndex){
        return;
    }

    // Added this: Save the Order pointer
    Order* temp = orders[fromIndex];

    // Remove it from its old position
    orders.erase (orders.begin() + fromIndex);

    // Insert it at its new position
    orders.insert(orders.begin() +toIndex, temp);

}


// Added this
// Return number of Orders
int OrdersList::size() const{

    return static_cast<int>(
        orders.size()
    );
}

// Added thsi
// Get an Order at a specific index
Order* OrdersList::getOrder(int index) const{

    if(index < 0 ||
       index >= static_cast<int>(orders.size())){

        return nullptr;
    }

    return orders[index];
}

// Stream insertion operator/ FIXED
std::ostream& operator<<(std::ostream& out, const OrdersList& list){

    if(list.orders.empty()){

        out << "OrdersList is empty." << std::endl;

        return out;
    }

    for(int i=0; i<static_cast<int>(list.orders.size()); i++){
        out << "[" << i << "] "<< *list.orders[i] << std::endl;
    }

    return out;
}


// New Functions for A2

// Getter for the Effect
std::string Order::getEffect() const{
    return effect;
}

// Checking if order was executed
bool Order::wasExecuted() const {
    return executed;
}

// Setting the neutral Player
void Order::setNeutralPlayer (Player* neutral){
    neutralPlayer = neutral;
}


}