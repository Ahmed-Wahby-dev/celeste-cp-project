#include <SFML/Graphics.hpp>
#include <string>
#include <iostream>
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

//=======GLOBAL VARIABLES=========
PlayerRecord players[MAX_PLAYERS];
int playerCount = 0;
RoomMap rooms[NUM_ROOMS];
Strawberry strawberries[MAX_STRAWBERRIES];
DashCrystal crystals[MAX_CRYSTALS];
Madeline madeline;
int currentRoom = 0;
Texture redTexture;
Texture blueTexture;
Sprite madelineSprite;

//=======FUNCTIONS=========
bool loadMadelineImages();
bool checkIsOnGround();
void setMadelineColor(bool isBlue);
void initRooms();
void load_room (int roomID);
void rendering(RenderWindow& window);
void renderRoomAndHUD(RenderWindow& window);
void loadRoomAndRespawn(int roomIndex);
void updateMovement(float dt);
void handleDash();
void handleSpringsAndCrystals();
bool handleHazardsStrawberriesAndExit();
void updateRanking(const string& name);

int main() {
    RenderWindow window(VideoMode(COLS * TILE, ROWS * TILE), "Celeste"); 
    window.setFramerateLimit(60);
    initRooms();
    if (!loadMadelineImages()) {
        cout << "shit";
        cin.get();
        return 1; // aashan law fe error fl uploading y'fl el program
    }
    load_room(0);
    
    Clock clock;

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        if (dt > 0.05f) dt = 0.05f;
        Event event;
        while (window.pollEvent(event))
        {
            if (event.type == Event::Closed) window.close();
        }
        
        updateMovement(dt);

        window.clear(Color(30, 30, 60));
        rendering(window);
        window.display();
    }
    return 0;
}

bool loadMadelineImages() {
    redTexture.loadFromFile("../assets/madeline_red.png");
    blueTexture.loadFromFile("../assets/madeline_blue.png");

    if (!redTexture.loadFromFile("../assets/madeline_red.png")) {
        cout << "Failed to load madeline_red.png\n";
        return false;
    }

    if (!blueTexture.loadFromFile("../assets/madeline_blue.png")) {
        cout << "Failed to load madeline_blue.png\n";
        return false;
    }

    madelineSprite.setTexture(redTexture);

    float scale = static_cast<float>(TILE) / redTexture.getSize().y;
    madelineSprite.setScale(scale, scale);
    return true;
}

void setMadelineColor(bool isBlue) { // hena bnzabt color el madeline hasab dashing wla la
    if (isBlue) {
        madelineSprite.setTexture(blueTexture);
    } else {
        madelineSprite.setTexture(redTexture);
    }
}
void initRooms() {
    const char* room0[ROWS] = {
        "########################",
        "#......................#",
        "#......................#",
        "#......................#",
        "#......................#",
        "#......................#",
        "#.....................E#",
        "#..................#####",
        "#......................#",
        "#...........####.......#",
        "#......................#",
        "#....####..............#",
        "#......................#",
        "#.P..........^^^.......#",
        "########################"
    };

    rooms[0].RoomID = 0;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            rooms[0].Grid[r][c] = room0[r][c];
            if (room0[r][c] == 'P') {            //da kda el madeline
                rooms[0].SpawnX = c * TILE;
                rooms[0].SpawnY = r * TILE;
            }
        }
    }
}

void load_room (int roomID) {
    currentRoom = roomID;
    madeline.X = rooms[roomID].SpawnX;
    madeline.Y = rooms[roomID].SpawnY;
    madeline.VelocityX = 0;
    madeline.VelocityY = 0;
    madeline.DashTimer = 0;
    madeline.FacingDirX = 1; 
    madeline.FacingDirY = 0;
    madeline.DeathCount = 0;
    madeline.Score = 0;
    madeline.CanDash = true;
    madeline.IsDashing = false;
}

void rendering(RenderWindow& window){
    RectangleShape tile(Vector2f(TILE, TILE));
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            char tileType = rooms[currentRoom].Grid[r][c];
            if (tileType == '#') {
                tile.setFillColor(Color(100, 100, 100)); // rock
            } 
            else if (tileType == '^') {
                tile.setFillColor(Color(255, 0, 0)); // spikes
            } 
            else if (tileType == 'S') {
                tile.setFillColor(Color(0, 255, 0)); // spring
            } 
            else if (tileType == 'E') {
                tile.setFillColor(Color(0, 0, 255)); // exit
            } 
            else {
                continue; // empty space
            }
            tile.setPosition(c * TILE, r * TILE);
            window.draw(tile);
        }
    }
    setMadelineColor(madeline.IsDashing);
    madelineSprite.setPosition(madeline.X, madeline.Y);
    window.draw(madelineSprite);
}
void updateMovement(float dt) {
    const float gravity = 900.0f;

    madeline.VelocityX = 0;
    
    //Reading Input

    if (Keyboard::isKeyPressed(Keyboard::A)) {
        madeline.VelocityX = -200;
    }
    if (Keyboard::isKeyPressed(Keyboard::D))
    {
        madeline.VelocityX = 200;
    }

    if (Keyboard::isKeyPressed(Keyboard::Space)) {
        madeline.VelocityY = -200;
    }
    
    madeline.VelocityY += gravity * dt;
    
    madeline.X += madeline.VelocityX * dt;
    madeline.Y += madeline.VelocityY * dt;
    
}

bool checkIsOnGround() {
    
}

