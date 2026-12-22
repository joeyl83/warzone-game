#ifndef ORDERS_H
#define ORDERS_H

#include <iostream>
#include <string>
#include <vector>
#include "LoggingObserver.h"

// Removed namespace std, since we removed it, we need to use the scope reoslution operator 


namespace Warzone{

class Player;
class Territory; 

// ============================= ORDER ===========================================
class Order : public Subject, public ILoggable {
    
    friend class GameEngine;
    protected:
        std::string description; //describe the action
        std::string effect;  //if the order is done, this shows the effect
        bool executed; //this shows if the order was done or no
        Player* issuer; // Current player that is playing the move
        Territory* sourceTerritory;
        Territory* targetTerritory;
        Player* targetPlayer;
        int armies;

        // New to A2
        Player* neutralPlayer;

    // Construtors
    public:
        Order();
        Order(const Order& order1); //copy constructor, copy an object in class ==> have a new object
        Order& operator=(const Order& other);  //operator overloading, 
        virtual ~Order();
        virtual bool validate() = 0; // Every subclass must validate itself
        virtual void execute() = 0;

        //Helper method used to make a deep copy of polymorphic Orders
        virtual Order* clone() const = 0;

        void setContext(Player* who, Territory* source = nullptr,
                        Territory* target = nullptr, int armyCount = 0,
                        Player* otherPlayer = nullptr);

        friend std::ostream& operator<<(std::ostream& out,
                                const Order& order);


        // New code for Assignment 2
        std::string getEffect() const; //Getter for Effect
        bool wasExecuted() const; // Checking if the order was executed
        
        void setNeutralPlayer(Player* neutral); // Setting the player neutral for Blockade
        std::string stringToLog() override;

    };

// ================= DEPLOY =================

class Deploy: public Order{
    public:
        Deploy();
        Deploy(const Deploy& other);
        Deploy& operator=(const Deploy& other);
        ~Deploy() override; // Added Destructor 
        bool validate() override;
        void execute() override;

        Order* clone() const override;

        friend std::ostream& operator<<(std::ostream& out,
                                const Deploy& order);
};


// ================= ADVANCE =================

class Advance: public Order{
    public:
        Advance();
        Advance(const Advance& other); //copy constructor
        Advance& operator=(const Advance& other);
        ~Advance() override; 
        bool validate() override;
        void execute() override;

        Order* clone() const override;

        friend std::ostream& operator<<( std::ostream& out,
                        const Advance& order);
};

// ================= BOMB =================

class Bomb: public Order{
    public:
        Bomb();
        Bomb(const Bomb& other);
        Bomb& operator=(const Bomb& other);
        ~Bomb() override; // Added Destructor
        bool validate() override;
        void execute() override;

        Order* clone() const override;

        friend std::ostream& operator<<( std::ostream& out,
                        const Bomb& order);
};


// ================= BLOCKADE =================

class Blockade: public Order{
    public:
        Blockade();
        Blockade(const Blockade& other);
        Blockade& operator=(const Blockade& other);
        ~Blockade() override; // Added Destructor
        bool validate() override;
        void execute() override;

        Order* clone() const override;

        friend std::ostream& operator<<( std::ostream& out,
                        const Blockade& order);
};

// ================= AIRLIFT =================

class Airlift: public Order{
    public:
        Airlift();
        Airlift(const Airlift& other);
        Airlift& operator=(const Airlift& other);
        ~Airlift() override; // Added Destructor
        bool validate() override;
        void execute() override;

        Order* clone() const override;

        friend std::ostream& operator<<( std::ostream& out,
                        const Airlift& order);
};


// ================= NEGOTIATE =================

class Negotiate: public Order{
    public:
        Negotiate();
        Negotiate(const Negotiate& other);
        Negotiate& operator=(const Negotiate& other);
        ~Negotiate() override; // Added destructor
        bool validate() override;
        void execute() override;

        Order* clone() const override;

        friend std::ostream& operator<<( std::ostream& out,
                        const Negotiate& order);
};


// ================= ORDERSLIST =================

class OrdersList : public Subject, public ILoggable{
    private:
        std::vector<Order*> orders;

    public:
        OrdersList();
        OrdersList(const OrdersList& other);
        OrdersList& operator=(const OrdersList& other);
        ~OrdersList();
        void addOrder(Order* order);
        void remove(int index);
        void move(int fromIndex, int toIndex); 
         std::string stringToLog() override;
        // Helper methods
        int size() const;

        Order* getOrder(int index) const;

        friend std::ostream& operator<<(std::ostream& out,
                                                const OrdersList& list);
};

}

#endif