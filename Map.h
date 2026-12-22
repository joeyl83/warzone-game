// Map module for the COMP 345 Warzone project.
// This header deliberately forward-declares Player to avoid circular includes.
#ifndef MAP_H
#define MAP_H

#include <fstream>
#include <iostream>
#include <string>
using std::string;
#include <vector>
using std::vector;


namespace Warzone {

class Player;
class MapLoader;


class Territory {
    public:
        int territoryID;
        std::string territoryName;
        int territoryContinentID;
        Territory** territoryBordersArray; // array of pointers to territory obj
        int territoryBordersCount;
        Player* territoryPlayer;
        int territoryTroopsCount;

        // constructors or related
        Territory(); // default
        Territory(const Territory& other); // copy constructor
        Territory& operator=(const Territory& other); // assignment operator
        void remakeTerritory(const Territory& oldTerritory); // helper used when copying the territory data
        ~Territory(); // destructor

        void territorySetup(std::string fileInput); // territoryID, territoryName, territoryContinentID
        void territoryBordersSetup(std::string fileInput, Territory mapAllTerritoriesArray[], int *bordersValidationArray, int numberOfTerritories); // territoryID, borderIDs (multiple, space ' ' as separation)

        // Extra count argument allows Map.cpp to reject an invalid ID safely.
        Territory* getTerritoryByID(Territory allCountriesArray[], int territoryIDSearch, int numberOfTerritories);

        void territoryUpdatePlayer(Player* player);
        void territoryIncreaseTroops(int numberIncrease);
        void territoryDecreaseTroops(int numberDecrease);
        void territoryConqueredBy();

        // support functions
        void displayInfo() const;
        friend std::ostream& operator<<(std::ostream& out, const Territory& territory);
};

// Continent owns its pointer Array (not the actual territory objects)
class Continent {
    public:
        int continentID;
        std::string continentName;
        int continentControlBonus;

        // an array of pointers pointing to territory objects
        Territory** continentTerritoriesArray;
        int continentTerritoriesCount;

        // constructors or related
        Continent(); // default
        Continent(const Continent& other); // copy constructor
        Continent& operator=(const Continent& other); // assignment operator
        void remakeContinent(const Continent &oldContinent);
        ~Continent(); // destructor

        void continentSetup(string fileInput, int continentIDInput); // continentName, continentControlBonus
        void continentTerritoriesCountingSetup(Continent mapAllContinentsArray[], int mapTotalContinentsNumber, Territory mapAllTerritoriesArray[], int mapTotalTerritoriesNumber);
        void continentTerritoriesListingSetup(Territory mapAllTerritoriesArray[], int mapTotalTerritoriesNumber);

        // Extra count argument allows Map.cpp to reject an invalid ID safely.
        Continent* getContinentByID(Continent mapAllContinentsArray[], int continentIDSearch, int mapTotalContinentsNumber);

        // support functions
        void displayInfo() const;
        friend std::ostream& operator<<(std::ostream& out, const Continent& continent);
};

class Map {
    public:
        string mapCurrentFile;
        Continent* mapAllContinents;
        int mapAllContinentsCount;
        Territory* mapAllTerritories;
        int mapAllTerritoriesCount;
        int* allBordersArrayValidation;

        // constructors or related
        Map();
        Map(const Map& other); // deep copy constructor
        Map& operator=(const Map& other); // deep copy assignment operator
        ~Map();

        // Returns false when the file cannot be loaded/parsed.
        // The driver can still call mapLoader(filename) without capturing the return value.
        bool mapLoader(string filename);
        bool validate() const;
        void displayAllInfo() const;
        void displayBelongToContinent(const Territory* territory) const;
        void displayBelongToPlayer(const Territory* territory) const;
        void distributeMap(const vector<Player*> &players);
        vector<Territory*> getTerritoriesToDefend(const Player* player) const;
        vector<Territory*> getTerritoriesToAttack(const Player* player) const;

        // support functions for safe assignment / printing
        void swap(Map& other) noexcept;
        friend std::ostream& operator<<(std::ostream& out, const Map& map);
};

// Separate loader class required by the assignment.
// The caller owns the Map* returned by loadMap() and must delete it.
class MapLoader {
    public:
        MapLoader();
        MapLoader(const MapLoader& other);
        MapLoader& operator=(const MapLoader& other);
        ~MapLoader();

        Map* loadMap(const std::string& filename) const;
        friend std::ostream& operator<<(std::ostream& out, const MapLoader& loader);
};

} // namespace Warzone

#endif
