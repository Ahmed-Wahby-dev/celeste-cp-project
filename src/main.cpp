#include <SFML/Graphics.hpp>
#include <string>
using namespace std;
using namespace sf;

//ma7adesh yelmes el kalam da, di asamy variables w structs mesh hanel3ab feeha 3ashan el code may3okesh
//keda keda we7na bneshta8al han8ayarhom bas f 7etathom fel code mesh hena

//=======CONSTANTS========= (all values set to min said in pdf of project idea)
const int ROWS = 15;
const int COLS = 24;
const int TILE = 32;
const int NUM_ROOMS = 3;
const int MAX_PLAYERS = 10;
const int MAX_STRAWBERRIES = 8;
const int MAX_CRYSTALS = 6;   

// ---- Structs (fields as in the PDF) ----
struct PlayerRecord {
    string Name;
    int BestScore;
    int StrawberriesCollected;
    int TotalDeaths;
    int RoomsCleared;
};

struct Madeline {
    float X, Y;
    float VelocityX, VelocityY;
    int DashTimer;
    int FacingDirX, FacingDirY;
    int DeathCount;
    int Score;
    bool CanDash, IsDashing;
    bool IsOnGround;
};

struct Strawberry {
    int ID, RoomID;
    float X, Y;
    int PointsValue;
    bool IsCollected;
};

struct DashCrystal {
    int ID, RoomID;
    float X, Y;
    bool IsActive;
    int RespawnTimer;
};

struct RoomMap {
    int RoomID;
    char Grid[ROWS][COLS];      // '#' rock, '^' spikes, 'S' spring,'P' spawn, 'E' exit, '.' empty
    float SpawnX, SpawnY;
};

PlayerRecord players[MAX_PLAYERS];
int playerCount = 0;
RoomMap rooms[NUM_ROOMS];
Strawberry strawberries[MAX_STRAWBERRIES];
DashCrystal crystals[MAX_CRYSTALS];
Madeline madeline;
int currentRoom = 0;

void renderRoomAndHUD(RenderWindow& window);
void loadRoomAndRespawn(int roomIndex);
void updateMovement();
void handleDash();
void handleSpringsAndCrystals();
bool handleHazardsStrawberriesAndExit();
void updateRanking(const string& name);

int main() {
    RenderWindow window(VideoMode(400, 300), "SFML test");
    while (window.isOpen()) {
        Event event;
        while (window.pollEvent(event))
            if (event.type == Event::Closed) window.close();
        window.clear(Color(30, 30, 60));
        window.display();
    }
    return 0;
}