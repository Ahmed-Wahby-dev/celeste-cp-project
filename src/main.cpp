#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <string>
#include <iostream>
#include <cmath>
#include <ctime>
#include <cstdlib> //for using the rand() in the death particles generator
#include <fstream> //file i/o library
using namespace std;
using namespace sf;

//ma7adesh yelmes el kalam da, di asamy variables w structs mesh hanel3ab feeha 3ashan el code may3okesh
//keda keda we7na bneshta8al han8ayarhom bas f 7etathom fel code mesh hena

//=======CONSTANTS========= (all values set to min said in pdf of project idea)
const int ROWS = 17;
const int COLS = 30;
const int TILE = 32;
const int NUM_ROOMS = 3;
const int MAX_PLAYERS = 50;
const int MAX_STRAWBERRIES = 8;
const int MAX_CRYSTALS = 6; 
const float JUMP_SPEED = 435;        //eljump el3adya
const float SPRING_MULTIPLIER = 1.5;   //spring ht5ly el jump *1.5
const float PIXEL_SCALE = 4;
const float MADELINE_SCALE = 3;
const float BTN_W = 220, BTN_H = 50;
const float BTN_X = (COLS * TILE - BTN_W) / 2.f;   // centered
const float BTN_Y = 200;                          // first button's y
const float DASH_DURATION = 0.15f;
const int ROOMS_READY = 3;   // 3adad el rooms elly etrasamet
const float MAX_STAMINA = 100;
const float STAMINA_DRAIN = 90;
const float STAMINA_REGEN = 30;
const string SAVE_FILE = "../assets/players.txt";
const int MAX_CRUMBLES = 12;           // max el crumble tiles elly momken yeb2o fel room wa7da
const int CRUMBLE_SHAKE_TIME = 40;     // frames 2bl ma elbolck y5tfy
const int CRUMBLE_RESPAWN_TIME = 180;  // frames l7d ma elblock yrg3
const int MAX_MYSTERY = 8;          // max number of mystery boxes in the whole game
const int MYSTERY_POINTS = 200;     // points given by the "points" result

struct PlayerRecord {
    string Name;
    int BestScore;
    int StrawberriesCollected;
    int TotalDeaths;
    int RoomsCleared;
    float BestTime; 
};

struct Madeline {
    float X, Y;
    float width, height;
    float VelocityX, VelocityY;
    float DashDirX, DashDirY;
    float DashTimer;
    int FacingDirX, FacingDirY;
    int DeathCount;
    int Score;
    bool CanDash, IsDashing;
    bool IsOnGround;
    bool IsClimbing;
    bool IsTouchingWall;
    float Stamina;
};

struct Strawberry {
    int ID, RoomID;
    float X, Y;
    int PointsValue = 100;
    bool IsCollected;
};

struct DashCrystal {
    int ID, RoomID;
    float X, Y;
    bool IsActive;
    int RespawnTimer;
};

struct CrumblePlatform {
    int RoomID;
    float X, Y;
    int State;   // 0 = 3ady, 1 = bythaz, 2 = el7ofra
    int Timer;   
};

struct MysteryBox {
    int RoomID;
    float X, Y;
    bool IsCollected;
};


struct RoomMap {
    int RoomID;
    char Grid[ROWS][COLS];      // '#' rock, '^' spikes, 'S' spring,'P' spawn, 'E' exit, '.' empty
    float SpawnX, SpawnY;
};
//Da struct law aayzen n create ay button
struct Button {
    string label;
    float X, Y, Width, Height;
};
/* ghoneim. dah el death particle 
(using float as datatypes betkhaly el transition as smooth as possible) 
*/
struct Particle {
    float X, Y;                  // 1: the position.
    float VelocityX, VelocityY;  // 2: the speed horizontally and vertically.
    float Life;                  // 3: the seconds before the particle disappears.
    bool IsActive;               // 4: if the particle is flying or not (bool because it is yes or no)
};

//=======GLOBAL VARIABLES=========

//el score beythsb 100 lel strawberry , -50 lel death
PlayerRecord players[MAX_PLAYERS] = {{"omar", 200, 3, 2, 2 , 60},
                                    {"ahmed", 200, 2, 0, 3 , 90},
                                    {"yassin", 150, 2, 1, 2, 120},
                                    {"mohamed", 150, 3, 3, 1, 150},
                                    {"abdullah", 100, 2, 2, 1, 180},
                                 };
int playerCount = 5;
int strawberryCount = 0;
int crystalCount = 0;
RoomMap rooms[NUM_ROOMS];
Strawberry strawberries[MAX_STRAWBERRIES];
DashCrystal crystals[MAX_CRYSTALS];
CrumblePlatform crumbles[MAX_CRUMBLES];
int crumbleCount = 0;
MysteryBox mysteryBoxes[MAX_MYSTERY];
int mysteryCount = 0;
int bonusStrawberries = 0;          // strawberries that came from mystery boxes
string mysteryMessage = "";         // the text shown after taking a box
float mysteryMessageTimer = 0;      // seconds left to show it
Madeline madeline;
int currentRoom = 0;
const int MAX_PARTICLES = 40; //ghoneim death particles 
Particle particles[MAX_PARTICLES];
Texture redTexture;
Texture blueTexture;
Sprite madelineSprite;
//ghoneim sound effects and music
SoundBuffer jumpBuffer, strawberryBuffer, deathBuffer, dashBuffer, springBuffer, exitBuffer, winBuffer;
Sound jumpSound, strawberrySound, deathSound, dashSound, springSound, exitSound, winSound;          
Music music;                                                        
//omar variables for menu and leaderboard
string state = "menu";    
Font font;
Texture iconBest, iconStrawberry, iconDeaths, iconRooms , iconTime;
const float ICON_SIZE = 28;
string typedName = "";      //el esm elly el player bykteb fih
string nameMessage = "";    //error message ta7t el box (masalan "Name can't be empty")
int currentPlayer = -1;     //index el player elly by-l3ab fel players[] array
const int MAX_NAME_LENGTH = 12;
bool shiftWasPressed = false;    // da variable bst5dmo 3lshan a check abl el dashing
float runTime = 0;               // speedrun timer: el sawany men awel el game

// buttons el screen elly btzhar law el esm mawgood fel leaderboard
Button btnStart       = {"Start Game",  BTN_X, BTN_Y,       BTN_W, BTN_H};
Button btnLeaderboard = {"Leaderboard", BTN_X, BTN_Y + 70,  BTN_W, BTN_H};
Button btnExit        = {"Exit",        BTN_X, BTN_Y + 140, BTN_W, BTN_H};
Button btnOverwrite   = {"Overwrite",   BTN_X, BTN_Y + 60,  BTN_W, BTN_H};
Button btnChangeName  = {"Change Name", BTN_X, BTN_Y + 130, BTN_W, BTN_H};
// buttons el pause menu
Button btnResume      = {"Resume",      BTN_X, BTN_Y,       BTN_W, BTN_H};
Button btnRestart     = {"Restart",     BTN_X, BTN_Y + 70,  BTN_W, BTN_H};
Button btnMainMenu    = {"Main Menu",   BTN_X, BTN_Y + 140, BTN_W, BTN_H};

Texture atlasTexture ;
Sprite tileSprite ; 
Texture bgTexture[3];   //0 = lvl1, 1 = lvl2, 2 = lvl3
Sprite  bgSprite[3];
//=======ANIMATION=========
const int RUN_FRAMES = 12;
int runX[RUN_FRAMES] = {129, 146, 162, 179, 196, 213, 230, 247, 264, 282, 299, 316};
int runW[RUN_FRAMES] = { 15,  15,  15,  15,  15,  15,  15,  16,  15,  15,  15,  15};
const int IDLE_X = 114;
const int IDLE_W = 13;
const int FRAME_TOP = 1;
const int FRAME_H = 18;
const float FRAME_TIME = 0.08f;   // seconds per frame

bool isRunning = false;
int animFrame = 0;
float animTimer = 0.f;
// dash frames
const int DASH_FRAMES = 3;
const int DASH_W = 24;           // every dash frame is 24 px wide
const int DASH_SIDE_TOP = 20;    // row for left / right / diagonal dashes
const int DASH_UP_TOP = 40;      // row for a straight up dash
// climb frames
const int CLIMB_FRAMES = 4;
const int CLIMB_X = 120;
const int CLIMB_TOP = 22;
const int CLIMB_W = 24;
const float CLIMB_FRAME_TIME = 0.1f;
float climbTime = 0;  
//=======ROOM OBJECTS (objects.png)=========
Texture objectTexture;
Sprite objectSprite;
const float OBJECT_SCALE = 2;    // 16 px picture -> 32 px TILE
const IntRect BERRY_RECT(0, 0, 16, 16);
const IntRect CRYSTAL_RECT(16, 0, 16, 16);
const IntRect CRYSTAL_USED_RECT(32, 0, 16, 16);
const IntRect SPIKE_RECT(48, 0, 16, 16);
const IntRect SPRING_RECT(64, 0, 16, 16);
const IntRect SPRING_UP_RECT(80, 0, 16, 16);
const int FLAG_FRAMES = 4;               // flag frames are 16x32, in the row at top = 16
const float FLAG_FRAME_TIME = 0.15f;     // seconds per flag frame
float objectTime = 0;                    // seconds played, moves the flag, strawberries and crystals
float springTimer = 0;                   // more than 0 = the spring is stretched
//=======RocksSprites========
IntRect rockTiles[16] = {
    IntRect(480,240,8,8),
    IntRect(480,216,8,8),
    IntRect(480,208,8,8),
    IntRect(480,200,8,8),
    IntRect(480,232,8,8),
    IntRect(480,272,8,8),
    IntRect(480,256,8,8),
    IntRect(480,184,8,8),
    IntRect(480,224,8,8),
    IntRect(480,264,8,8),
    IntRect(480,248,8,8),
    IntRect(480,176,8,8),
    IntRect(480,192,8,8),
    IntRect(480,168,8,8),
    IntRect(480,160,8,8),
    IntRect(520,160,8,8)
};

//=======FUNCTIONS=========
bool loadMadelineImages();
bool loadTileAtlas();
void setMadelineColor(bool isBlue);
void initRooms();
void checkIsOnGround();
void initObjects();
void startNewGame();
void loadRoom (int roomID);
void rendering(RenderWindow& window);
void drawObject(RenderWindow& window, IntRect rect, float x, float y);
void renderRoomAndHUD(RenderWindow& window);
void loadRoomAndRespawn(int roomIndex);
char getTileAt(int x, int y);
bool isRockAt(int r, int c);
bool touches(float x, float y);
bool isSolid(int x, int y);
bool isoutofbounds();
bool touchingspikes();
void updateMovement(float dt);
void handleWallCollisions();
void handleVerticalCollisions();
void handleDash(float dt);
void handleSpringsAndCrystals();
void handleHazardsStrawberriesAndExit();
void respawnPlayer(int roomID);
void updateRanking(const string& name);
//functions gdeeda omar 3ashan el menu w el leaderboard
bool loadFont();
bool isMouseOver(const Button& b, RenderWindow& window);
void drawButton(RenderWindow& window, const Button& b);
void drawTextCentered(RenderWindow& window, const string& s, float y, int size, Color color);
void mainMenu(RenderWindow& window);
void drawNameEntry(RenderWindow& window);
void drawLeaderboard(RenderWindow& window);
int findPlayer(const string& name);
void takeTheName(const Event& event);
void submitName();
void drawNameExists(RenderWindow& window);
void drawTextAt(RenderWindow& window, const string& s, float x, float y, int size, Color color);
bool loadIcons();
void drawRock(RenderWindow& window, int r, int c, float shakeX);
void drawIcon(RenderWindow& window, Texture& texture, float x, float y);
void drawLeaderboard(RenderWindow& window);
void drawPauseMenu(RenderWindow& window);
void updateAnimation(float dt) ;
void drawHud(RenderWindow& window);
void spawnDeathParticles(float x, float y);   
void updateParticles(float dt);               
void drawParticles(RenderWindow& window);     
bool loadSounds();
int countStrawberries();
void drawWinScreen(RenderWindow& window);
void handleCrumblePlatforms();
void resetCrumbles();
string timer(float seconds);
void savePlayers();
void loadPlayers();
void saveRoomGrid(int room);
void loadRoomGrid(int room);
void drawStaminaBar(RenderWindow& window);
void handleVerticalInput(float dt);
void handleMysteryBoxes(float dt);
int main() {
    srand(time(0));
    RenderWindow window(VideoMode(COLS * TILE, ROWS * TILE), "Celeste");
    window.setFramerateLimit(60);
    initRooms();
    for (int i = 0 ; i < ROOMS_READY ; i++){
        loadRoomGrid(i) ; 
    }
    initObjects();
    loadPlayers(); 
    if (!loadMadelineImages()){
        cin.get();
        return 1;
    }
    if (!loadTileAtlas()) {
        cin.get();
        return 1;
    }
  
    if (!loadFont()) {
        cin.get();
        return 1;
    }
    if (!loadIcons()) {
        cin.get();
        return 1;
    }
        if (!loadSounds()) {
        cin.get();
        return 1;
    }
    loadRoom(0);

    Clock clock;

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        if (dt > 0.05f) dt = 0.05f;

        Event event;
        while (window.pollEvent(event))
        {
            if (event.type == Event::Closed) window.close();

            bool leftClick = event.type == Event::MouseButtonPressed &&
                             event.mouseButton.button == Mouse::Left;

            // Esc goes back to the menu
            if (event.type == Event::KeyPressed && event.key.code == Keyboard::Escape) {
                if (state != "menu") state = "menu";
            }
            // Tab: pause / resume
            else if (event.type == Event::KeyPressed && event.key.code == Keyboard::Tab
                    && (state == "playing" || state == "paused")) {
                if (state == "playing") state = "paused";
                else                    state = "playing";
            }
            // click on a pause menu button
            else if (state == "paused" && leftClick) {
                if (isMouseOver(btnResume, window)) {
                    state = "playing";
                }
                else if (isMouseOver(btnRestart, window)) {
                    startNewGame();
                    state = "playing";
                }
                else if (isMouseOver(btnMainMenu, window)) {
                    state = "menu";
                }
            }
            // click on a menu button
            else if (state == "menu" && leftClick) {
                if (isMouseOver(btnStart, window)) {
                    typedName = "";        // kol mara nebda2 b box fadya
                    nameMessage = "";
                    state = "name_entry";
                }
                else if (isMouseOver(btnLeaderboard, window)) {
                    state = "leaderboard";
                }
                else if (isMouseOver(btnExit, window)) {
                    window.close();
                }
            }
            // typing the name (Enter = submit)
            else if (state == "name_entry") {
                takeTheName(event);
            }
            // el esm mawgood: overwrite / continue / change name
            else if (state == "name_exists" && leftClick) {
                if (isMouseOver(btnOverwrite, window)) {
                    players[currentPlayer].BestScore = 0;
                    players[currentPlayer].StrawberriesCollected = 0;
                    players[currentPlayer].TotalDeaths = 0;
                    players[currentPlayer].RoomsCleared = 0;
                    players[currentPlayer].BestTime = 0; 
                    startNewGame();
                    state = "playing";
                }
                else if (isMouseOver(btnChangeName, window)) {
                    currentPlayer = -1;
                    nameMessage = "";
                    state = "name_entry";
                }



            }
                // Enter fel win screen -> el leaderboard
                else if (state == "win" && event.type == Event::KeyPressed && event.key.code == Keyboard::Enter) {
                    state = "leaderboard";
                }
        }   

        // game logic runs only while playing
        if (state == "playing") {
            runTime += dt; 
            updateMovement(dt);
            updateAnimation(dt);
            handleSpringsAndCrystals();
            handleMysteryBoxes(dt);
            handleCrumblePlatforms();
            handleHazardsStrawberriesAndExit();
            updateParticles(dt);
        }
        // the music was paused for the win continue it once we leave the win screen
        if (state != "win" && music.getStatus() == Music::Paused) {
            music.play();
        }
        // draw the active screen
        window.clear(Color(10, 10, 10));
        if (state == "menu")             mainMenu(window);
        else if (state == "name_entry")  drawNameEntry(window);
        else if (state == "name_exists") drawNameExists(window);
        else if (state == "leaderboard") drawLeaderboard(window);
        else if (state == "playing"){
            rendering(window);
            drawParticles(window);
            drawHud(window);
        }
        else if (state == "paused")      drawPauseMenu(window);
        else if (state == "win")         drawWinScreen(window);
        window.display();

    }   
    savePlayers();
    return 0;
}   

bool loadMadelineImages() {
    redTexture.loadFromFile("../assets/TEXTURE_ATLAS.png");
    blueTexture.loadFromFile("../assets/madeline_dash.png");

    if (!redTexture.loadFromFile("../assets/TEXTURE_ATLAS.png")) {
        cout << "Failed to load TEXTURE_ATLAS.png\n";
        return false;
    }

    if (!blueTexture.loadFromFile("../assets/madeline_dash.png")) {
        cout << "Failed to load madeline_blue.png\n";
        return false;
    }

    madelineSprite.setTexture(redTexture);

    float scale = static_cast<float>(TILE) / redTexture.getSize().y;
    madelineSprite.setScale(scale, scale);
    return true;
}
bool loadTileAtlas() {
    if (!atlasTexture.loadFromFile("../assets/Tilesets-Foreground.png")) {
        cout << "Failed to load Tilesets-Foreground.png\n";
        return false;
    }
    tileSprite.setTexture(atlasTexture);
    tileSprite.setScale(4, 4);   // 8px tile -> 32px TILE
    if (!objectTexture.loadFromFile("../assets/objects.png")) {
        cout << "Failed to load objects.png\n";
        return false;
    }
    objectSprite.setTexture(objectTexture);
    objectSprite.setScale(OBJECT_SCALE, OBJECT_SCALE);
    for (int i = 0; i < 3; i++) {
        if (!bgTexture[i].loadFromFile("../assets/bg" + to_string(i) + ".png")) {
            cout << "Failed to load bg" << i << ".png\n";
            return false;
        }
        bgSprite[i].setTexture(bgTexture[i]);
        bgSprite[i].setScale(3, 3);   // 320 px -> 960 px
        int bgHeight = bgTexture[i].getSize().y; //law esta5demt .getSize().y 3alatool ta7t byeb2a unsigned int fa el bg btetla3 f makan 8alat
        bgSprite[i].setPosition(0, ROWS * TILE - bgHeight * 3);   // stick to bottom
    }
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
    // Room 1 (easy): jump the spikes, take the spring up the shaft, then dash left over the wide spike pit
    const char* room0[ROWS] = {
        "##############################",
        "#............................#",
        "#............................#",
        "#............................#",
        "#............................#",
        "#.................B..........#",
        "#............................#",
        "#..........Q.................#",
        "#...E........................#",
        "########^^^^^^^#######.......#",
        "######################.......#",
        "#............................#",
        "#.............B..............#",
        "#............................#",
        "#.............##.........S...#",
        "#.P.....^^....##...^^^...#...#",
        "##############################"
    };

    // Room 2 (medium): dash + crystal over the pit, climb the wall on the right, then cross the crumbling platforms to the left
    const char* room1[ROWS] = {
        "##############################",
        "#............................#",
        "#..............B.............#",
        "#....E.....................B.#",
        "#.######.....................#",
        "#.....................Q......#",
        "#............................#",
        "#.......S....................#",
        "##########..XX...XX..###.....#",
        "#########^^^^^^^^^^^^###..####",
        "########################..####",
        "#.........................####",
        "#.............C......B....####",
        "#.....Q...................####",
        "#.........................####",
        "#.P......^^^^^^^^^^.......####",
        "##############################"
    };

    // Room 3 (hard): everything together. crumbling platforms and a crystal, spring + climb, then a crystal in the air to reach the flag
    const char* room2[ROWS] = {
        "##############################",
        "#............................#",
        "#..........B.................#",
        "#....E.......................#",
        "########...................B.#",
        "########.....................#",
        "########..C................###",
        "########...................###",
        "########......XX....####...###",
        "########^^^^^^^^^^^^####...###",
        "########################...###",
        "#..........................###",
        "#...........Q..C..B........###",
        "#..........................###",
        "#........XX..........XX....###",
        "#.P......................S.###",
        "######^^^^^^^^^^^^^^^^^^#######"
    };
    // ---- copy room 0 ----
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

    // ---- copy room 1 ----
    rooms[1].RoomID = 1;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            rooms[1].Grid[r][c] = room1[r][c];
            if (room1[r][c] == 'P') {
                rooms[1].SpawnX = c * TILE;
                rooms[1].SpawnY = r * TILE;
            }
        }
    }

        // ---- copy room 2 ----
    rooms[2].RoomID = 2;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            rooms[2].Grid[r][c] = room2[r][c];
            if (room2[r][c] == 'P') {
                rooms[2].SpawnX = c * TILE;
                rooms[2].SpawnY = r * TILE;
            }
        }
    }
}
void initObjects() {
    strawberryCount = 0;
    crystalCount = 0;
    for (int room = 0; room < NUM_ROOMS; room++) {
        for (int r = 0; r < ROWS; r++) {
            for (int c = 0; c < COLS; c++) {
                char t = rooms[room].Grid[r][c];
                if (t == 'B' && strawberryCount < MAX_STRAWBERRIES) {
                    strawberries[strawberryCount].ID = strawberryCount;
                    strawberries[strawberryCount].RoomID = room;
                    strawberries[strawberryCount].X = c * TILE;
                    strawberries[strawberryCount].Y = r * TILE;
                    strawberries[strawberryCount].IsCollected = false;
                    strawberryCount++;
                    rooms[room].Grid[r][c] = '.';   // the tile is empty now; the strawberry is drawn from the array
                }
                else if (t == 'C' && crystalCount < MAX_CRYSTALS) {
                    crystals[crystalCount].ID = crystalCount;
                    crystals[crystalCount].RoomID = room;
                    crystals[crystalCount].X = c * TILE;
                    crystals[crystalCount].Y = r * TILE;
                    crystals[crystalCount].IsActive = true;
                    crystals[crystalCount].RespawnTimer = 0;
                    crystalCount++;
                    rooms[room].Grid[r][c] = '.';
                }
                else if (t == 'X' && crumbleCount < MAX_CRUMBLES) 
                {
                    crumbles[crumbleCount].RoomID = room;
                    crumbles[crumbleCount].X = c * TILE;
                    crumbles[crumbleCount].Y = r * TILE;
                    crumbles[crumbleCount].State = 0;
                    crumbles[crumbleCount].Timer = 0;
                    crumbleCount++;
                    
                }
                else if (t == 'Q' && mysteryCount < MAX_MYSTERY) 
                {
                    mysteryBoxes[mysteryCount].RoomID = room;
                    mysteryBoxes[mysteryCount].X = c * TILE;
                    mysteryBoxes[mysteryCount].Y = r * TILE;
                    mysteryBoxes[mysteryCount].IsCollected = false;
                    mysteryCount++;
                    rooms[room].Grid[r][c] = '.';   // the box is drawn from the array, like the strawberry
                }
            }
        }
    }
}

void startNewGame(){
    //reset el strawberries collected
    for (int i = 0; i < strawberryCount; i++) {
        strawberries[i].IsCollected = false;
    }
    resetCrumbles();
    for (int i = 0; i < mysteryCount; i++) 
    {
        mysteryBoxes[i].IsCollected = false;
    }
    bonusStrawberries = 0;
    mysteryMessageTimer = 0; 
    loadRoom(0);
    madeline.DeathCount = 0;
    madeline.Score = 0;
    runTime = 0;
}

void loadRoom (int roomID) {
    currentRoom = roomID;
    //Hena ba7seb el size bta3 madeline 3ashan n3raf el collision w el rendering
    madeline.width  = 8  * MADELINE_SCALE;
    madeline.height = FRAME_H * MADELINE_SCALE;
    madeline.X = rooms[roomID].SpawnX;
    madeline.Y = rooms[roomID].SpawnY + TILE - madeline.height;
    madeline.VelocityX = 0;
    madeline.VelocityY = 0;
    madeline.DashTimer = 0;
    madeline.FacingDirX = 1; 
    madeline.FacingDirY = 0;
    //madeline.DeathCount = 0; momken neraga3o law 3ayzeen el yeb2a fi deathcount per room
    madeline.Score = 0; //per room
    madeline.CanDash = true;
    madeline.IsDashing = false;
    madeline.Stamina = MAX_STAMINA;
    madeline.IsClimbing = false;
}

// draws one picture from objects.png with its top left corner at (x, y)
void drawObject(RenderWindow& window, IntRect rect, float x, float y) {
    objectSprite.setTextureRect(rect);
    objectSprite.setPosition(x, y);
    window.draw(objectSprite);
}

void drawRock(RenderWindow& window, int r, int c, float shakeX) {
    int index = 0;
    if (isRockAt(r - 1, c)) index += 1;   // up
    if (isRockAt(r + 1, c)) index += 2;   // down
    if (isRockAt(r, c - 1)) index += 4;   // left
    if (isRockAt(r, c + 1)) index += 8;   // right
    IntRect rect = rockTiles[index];
    if (index != 15) rect.left += ((r + c) % 4) * 8;          // 1 of 4 edge versions
    else             rect.top = 160 + ((r * 3 + c) % 12) * 8;  // 1 of 12 inside pieces
    tileSprite.setTextureRect(rect);

    // inner corners: replace the tile picked above when a diagonal is empty
    if (index == 15) {
        if(!isRockAt(r - 1, c - 1)) tileSprite.setTextureRect(IntRect(512,184,8,8));
        else if (!isRockAt(r - 1, c + 1)) tileSprite.setTextureRect(IntRect(512,168,8,8));
        else if (!isRockAt(r + 1, c - 1)) tileSprite.setTextureRect(IntRect(512,176,8,8));
        else if (!isRockAt(r + 1, c + 1)) tileSprite.setTextureRect(IntRect(512,160,8,8));
    }

    tileSprite.setPosition(c * TILE, r * TILE);
    window.draw(tileSprite);
    
    tileSprite.setPosition(c * TILE + shakeX, r * TILE);
    window.draw(tileSprite);
}

void rendering(RenderWindow& window){
    //render Room
    window.draw(bgSprite[currentRoom]);
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            char currentTileChar = getTileAt(r, c);
            if (currentTileChar == '#') {
                drawRock(window, r, c, 0); //0 yeb2a not X aw shaking ya3ny
                continue;
            }
            else if (currentTileChar == '^') {
                drawObject(window, SPIKE_RECT, c * TILE, r * TILE);
            }
            else if (currentTileChar == 'S') {
                if (springTimer > 0) drawObject(window, SPRING_UP_RECT, c * TILE, r * TILE);
                else                 drawObject(window, SPRING_RECT, c * TILE, r * TILE);
            }
            else if (currentTileChar == 'E') {
                int flagFrame = (int)(objectTime / FLAG_FRAME_TIME) % FLAG_FRAMES;   // 0, 1, 2, 3
                IntRect flagRect(flagFrame * 16, 16, 16, 32);
                drawObject(window, flagRect, c * TILE, (r - 1) * TILE);   // 2 tiles tall, so start 1 tile higher
            }
        }
    }

    // strawberries and crystals float up and down by 3 pixels
    int floatY = sin(objectTime * 3) * 3;

    //render strawberries
    for (int i = 0; i < strawberryCount; i++) {
        if (strawberries[i].RoomID != currentRoom) continue;
        if (strawberries[i].IsCollected) continue;
        drawObject(window, BERRY_RECT, strawberries[i].X, strawberries[i].Y + floatY);
    }

    //render dash crystals
    for (int i = 0; i < crystalCount; i++) {
        if (crystals[i].RoomID != currentRoom) continue;
        if (crystals[i].IsActive) drawObject(window, CRYSTAL_RECT, crystals[i].X, crystals[i].Y + floatY);
        else                      drawObject(window, CRYSTAL_USED_RECT, crystals[i].X, crystals[i].Y);   // outline while it respawns
    }
    //render crumbling platforms
    RectangleShape crumbleBlock(Vector2f(TILE, TILE));
    crumbleBlock.setFillColor(Color(150, 150, 150));   // grey
    for (int i = 0; i < crumbleCount; i++) {
        if (crumbles[i].RoomID != currentRoom) continue;
        if (crumbles[i].State == 2) continue;          // broken: draw nothing, so we see the hole

        float shakeX = 0;
        if (crumbles[i].State == 1) {
            // btthz 2 pixel ymeen w shamal kol 2 frames
            if (crumbles[i].Timer % 4 < 2) shakeX = -2;
            else                           shakeX = 2;
        }
        int r = crumbles[i].Y / TILE;
        int c = crumbles[i].X / TILE;
        // tileSprite.setColor(Color(255, 200, 170)); //orange tint fel crumbling platforms
        drawRock(window, r, c, shakeX);
        // tileSprite.setColor(Color::White); 
    }
    //render mystery boxes: purple square with a white "?"
    RectangleShape mysteryShape(Vector2f(TILE - 8, TILE - 8));
    mysteryShape.setFillColor(Color(150, 60, 200));   // purple
    for (int i = 0; i < mysteryCount; i++) {
        if (mysteryBoxes[i].RoomID != currentRoom) continue;
        if (mysteryBoxes[i].IsCollected) continue;
        mysteryShape.setPosition(mysteryBoxes[i].X + 4, mysteryBoxes[i].Y + 4 + floatY);
        window.draw(mysteryShape);
        drawTextAt(window, "?", mysteryBoxes[i].X + 11, mysteryBoxes[i].Y + 3 + floatY, 22, Color::White);
    }

       // ---- Madeline ----
    // blue hair = dash is used, normal hair = dash is ready
    setMadelineColor(madeline.IsDashing || !madeline.CanDash);

    IntRect rect;
    float dashTime = DASH_DURATION - madeline.DashTimer;   // seconds since the dash started
    if (madeline.IsDashing) {
        int dashFrame = dashTime / DASH_DURATION * DASH_FRAMES;   // 0, 1, 2
        if (dashFrame >= DASH_FRAMES) dashFrame = DASH_FRAMES - 1;

        int top = DASH_SIDE_TOP;
        if (madeline.DashDirX == 0) top = DASH_UP_TOP;
        rect = IntRect(dashFrame * DASH_W, top, DASH_W, FRAME_H);
    }

    else if (madeline.IsClimbing) {
        int climbFrame = (int)(climbTime / CLIMB_FRAME_TIME) % CLIMB_FRAMES;   // 0, 1, 2, 3
        rect = IntRect(CLIMB_X + climbFrame * CLIMB_W, CLIMB_TOP, CLIMB_W, FRAME_H);
    }

    else if (isRunning) rect = IntRect(runX[animFrame], FRAME_TOP, runW[animFrame], FRAME_H);
    else                rect = IntRect(IDLE_X, FRAME_TOP, IDLE_W, FRAME_H);

    madelineSprite.setTextureRect(rect);
    madelineSprite.setOrigin(rect.width / 2.f, rect.height);
    madelineSprite.setScale(MADELINE_SCALE * madeline.FacingDirX, MADELINE_SCALE);

    float drawX = madeline.X + madeline.width / 2.f;
    float drawY = madeline.Y + madeline.height;

    // trail: 3 faded copies behind her while dashing
    if (madeline.IsDashing) {
        for (int i = 3; i >= 1; i--) {
            float back = i * 32;                      // how far behind her, in pixels
            if (back > dashTime * 700) continue;      // she has not moved that far yet
            madelineSprite.setColor(Color(120, 190, 255, 220 - i * 50));
            madelineSprite.setPosition(drawX - madeline.DashDirX * back, drawY - madeline.DashDirY * back);
            window.draw(madelineSprite);
        }
        madelineSprite.setColor(Color::White);        // back to normal colours
    }

    madelineSprite.setPosition(drawX, drawY);
    window.draw(madelineSprite);

    drawStaminaBar(window);
}

char getTileAt(int x, int y){
    char currentTileChar = rooms[currentRoom].Grid[x][y];
    return currentTileChar;
}
bool isRockAt(int r, int c) {
    if (r < 0 || r >= ROWS || c < 0 || c >= COLS) return true;
    return getTileAt(r, c) == '#' || getTileAt(r, c) == 'X';
}
// 3amalt changes baseeta 3lshan el collision yb2a 3ala asas el size bta3 madeline msh 3ala asas el tile size
bool touches(float x, float y) {
    return madeline.X < x + TILE && madeline.X + madeline.width > x &&
           madeline.Y < y + TILE && madeline.Y + madeline.height > y;
}

bool touchingspikes() {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (getTileAt(r, c) == '^' && touches(c * TILE, r * TILE)) {
                return true;
            }
        }
    }
    return false;
}

bool isoutofbounds() {
if (madeline.Y > ROWS * TILE){
return true; 
}
if (madeline.X > COLS * TILE){
    return true;
}
if ((madeline.X + madeline.width) < 0) {
    return true;
}
return false;
}

bool isSolid(int x, int y) {

    // Check if the coordinates are outside the room
    if (x < 0 || x >= ROWS || y < 0 || y >= COLS) {
        return true;
    }

    return getTileAt(x, y) == '#' || getTileAt(x, y) == 'X';   // X = crumble block
}

void updateMovement(float dt) {

    checkIsOnGround();

    handleDash(dt);

    if (!madeline.IsDashing) {

        // Reading horizontal input
        madeline.VelocityX = 0;

        if (Keyboard::isKeyPressed(Keyboard::A)) {
            madeline.VelocityX = -200;
        }

        if (Keyboard::isKeyPressed(Keyboard::D)) {
            madeline.VelocityX = 200;
        }
    }

    // Updating X position
    madeline.X += madeline.VelocityX * dt;

    // Handling wall collisions
    handleWallCollisions();

    // Handling climbing, jumping, and gravity
    if (!madeline.IsDashing) {
        handleVerticalInput(dt);
    }

    // Updating Y position
    madeline.Y += madeline.VelocityY * dt;

    // Handling ground and ceiling collisions
    checkIsOnGround();
    handleVerticalCollisions();
    checkIsOnGround();

    // Restoring dash
    if (madeline.IsOnGround && !madeline.IsDashing) {
        madeline.CanDash = true;
    }

    // Restoring stamina
    if (madeline.IsOnGround) {
        madeline.Stamina = MAX_STAMINA;
    }
}

void handleSpringsAndCrystals(){
    //handle Crystals
    for (int i = 0; i < crystalCount; i++) {
        if (crystals[i].RoomID != currentRoom) continue;

        if (crystals[i].IsActive && touches(crystals[i].X, crystals[i].Y) && !madeline.CanDash) {
            crystals[i].IsActive = false;
            crystals[i].RespawnTimer = 150;
            madeline.CanDash = true;
        }

        if (!crystals[i].IsActive) {
            crystals[i].RespawnTimer--;
            if (crystals[i].RespawnTimer <= 0) {
                crystals[i].IsActive = true;
            }
        }
    }

    //handle Springs
    // we look at every tile in the room and check if it is a spring 'S'
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {

            if (getTileAt(r, c) == 'S' && touches(c * TILE, r * TILE) && madeline.VelocityY >= 0) {

                madeline.VelocityY = -JUMP_SPEED * SPRING_MULTIPLIER; //lma ylms el spring y3ml jump *2
                springTimer = 0.2f;   // show the stretched spring for 0.2 seconds
                springSound.play();
                madeline.IsOnGround = false;   // mb2tash 3la el ground 3ashan y3ml jump tani
                madeline.CanDash = true;
            }
        }
    }
}
void handleHazardsStrawberriesAndExit(){
    //handling strawberries
    for (int i = 0; i < strawberryCount; i++) {
        if (touches(strawberries[i].X, strawberries[i].Y) && strawberries[i].RoomID == currentRoom && !strawberries[i].IsCollected) {
            strawberries[i].IsCollected = true;
            strawberrySound.play();
            players[currentPlayer].StrawberriesCollected += 1;
            madeline.Score += strawberries[i].PointsValue;
            players[currentPlayer].BestScore = max(players[currentPlayer].BestScore, madeline.Score);
        }
    } // wahby check ana zawedt braces 3alashan lama yeegy ye7seb el strawberries ye7sebha lewa7daha 3alashan law mafeesh braces msh haykamel el loops (claude) 
            // handling el exit 'E'
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (getTileAt(r, c) == 'E' && touches(c * TILE, r * TILE)) {

                // nesaggel en el player 5allas el room di
                if (currentRoom + 1 > players[currentPlayer].RoomsCleared) {
                    players[currentPlayer].RoomsCleared = currentRoom + 1;
                }
                
                if (currentRoom + 1 < ROOMS_READY) {
                    exitSound.play();
                    loadRoom(currentRoom + 1);   // nro7 lel room elly ba3daha
                }
                else {
                    if (players[currentPlayer].BestTime == 0 || runTime < players[currentPlayer].BestTime) {
                            players[currentPlayer].BestTime = runTime;
                    }
                    savePlayers();
                    music.pause();
                    winSound.play();
                    state = "win";       // 5allas kol el rooms
                }
                return;
            }
        }
    }



    // handling spikes and falling out of the room
    if (touchingspikes() || isoutofbounds()) {
        spawnDeathParticles(madeline.X, madeline.Y);
        deathSound.play();
        respawnPlayer(currentRoom);
        cout << "Deaths: " << madeline.DeathCount << "\n";
        return;
    }
}
    //lesa fadel el room transition aw el exit w momken n2asem
    //w n5ally kol wa7da function 3ashan yeb2a andaf azon


void respawnPlayer(int roomID){
    madeline.X = rooms[roomID].SpawnX;
    madeline.Y = rooms[roomID].SpawnY + TILE - madeline.height;
    madeline.VelocityX = 0;
    madeline.VelocityY = 0;
    madeline.DashTimer = 0;
    madeline.FacingDirX = 1; 
    madeline.FacingDirY = 0;

    madeline.DeathCount += 1;
    players[currentPlayer].TotalDeaths += 1;   
    madeline.Score -= 50;
    if (madeline.Score < 0){
        madeline.Score = 0;
    }
    madeline.CanDash = true;
    madeline.IsDashing = false;
    madeline.Stamina = MAX_STAMINA;
}


void updateAnimation(float dt) {
    objectTime += dt;
    springTimer -= dt;

    if (madeline.IsClimbing) climbTime += dt;
    else {climbTime = 0;}

    if (madeline.VelocityX > 0) madeline.FacingDirX = 1;
    if (madeline.VelocityX < 0) madeline.FacingDirX = -1;

    bool nowRunning = (madeline.VelocityX != 0);
    if (nowRunning != isRunning) {      // switched between idle and running
        isRunning = nowRunning;
        animFrame = 0;
        animTimer = 0.f;
    }

    if (isRunning) {
        animTimer += dt;
        if (animTimer >= FRAME_TIME) {
            animTimer -= FRAME_TIME;
            animFrame++;
            if (animFrame >= RUN_FRAMES) animFrame = 0;
        }
    }
}

void checkIsOnGround() {
    // Getting all the variables we need to check if she is grounded or not

    float bottom = madeline.Y + madeline.height;
    int row = bottom / TILE;
    int leftCol = madeline.X / TILE;
    int rightCol = (madeline.X + madeline.width - 1) / TILE;

    // Checks if she is outside the grid or if she is touching the ground

    if (row < 0 || row >= ROWS || leftCol < 0 || leftCol >= COLS 
        || rightCol < 0 || rightCol >= COLS || isSolid(row, leftCol) || isSolid(row, rightCol)) {
        madeline.IsOnGround = true;
    }
    else {
        madeline.IsOnGround = false;
    }
}

void handleWallCollisions() {
    madeline.IsTouchingWall = false;
    // Handling right wall collisions (Vx > 0)

    if(madeline.VelocityX > 0) {
        int Col = (madeline.X + madeline.width) / TILE;

        int topRow = madeline.Y / TILE;
        int midRow = (madeline.Y + madeline.height / 2) / TILE;
        int bottomRow = (madeline.Y + madeline.height - 1) / TILE;

        if(isSolid(topRow, Col) || isSolid(midRow, Col) || isSolid(bottomRow, Col)) {
            madeline.IsTouchingWall = true;
            madeline.X = Col * TILE - madeline.width;
            madeline.VelocityX = 0;
        }
    }


    // Handling left wall collisions (Vx < 0)

    else if (madeline.VelocityX < 0) {
        int Col = madeline.X / TILE;
        
        int topRow = madeline.Y / TILE;
        int midRow = (madeline.Y + madeline.height / 2) / TILE;
        int bottomRow = (madeline.Y + madeline.height - 1) / TILE;

        if (isSolid(topRow, Col) || isSolid(bottomRow, Col) || isSolid(midRow, Col)) {
            madeline.IsTouchingWall = true;
            madeline.X = (Col + 1) * TILE;
            madeline.VelocityX = 0;
        }

    }

    if (madeline.VelocityX == 0) {

        int Col;

        if (madeline.FacingDirX == 1) {
            Col = (madeline.X + madeline.width) / TILE;
        }
        else {
            Col = (madeline.X - 1) / TILE;       
        }

        int topRow = madeline.Y / TILE;
        int midRow = (madeline.Y + madeline.height / 2) / TILE;
        int bottomRow = (madeline.Y + madeline.height - 1) / TILE;

        if (isSolid(topRow, Col) ||
            isSolid(midRow, Col) ||
            isSolid(bottomRow, Col)) {

            madeline.IsTouchingWall = true;
        }
}
}


void handleVerticalCollisions() {
    // Handling Ground Collisions

    if (madeline.IsOnGround && madeline.VelocityY > 0) {
        int row = (madeline.Y + madeline.height) / TILE;
        float tileTop = row * TILE;

        madeline.Y = tileTop - madeline.height;
        madeline.VelocityY = 0;
    }
    
    // Handling Ceiling Collisions

    if (madeline.VelocityY < 0) {

        int row = (int)floor(madeline.Y / TILE);

        int leftCol = madeline.X / TILE;
        int rightCol = (madeline.X + madeline.width - 1) / TILE;

        if (isSolid(row, leftCol) || isSolid(row, rightCol)) {

            float tileBottom = (row + 1) * TILE;

            madeline.Y = tileBottom;
            madeline.VelocityY = 0;
        }
    }
}

bool loadFont() {
    if (!font.loadFromFile("../assets/font.ttf")) {
        cout << "Failed to load font.ttf\n";
        return false;
    }
    return true;
}

bool isMouseOver(const Button& b, RenderWindow& window) {
    Vector2i mouse = Mouse::getPosition(window);
    return mouse.x >= b.X && mouse.x <= b.X + b.Width &&
           mouse.y >= b.Y && mouse.y <= b.Y + b.Height;
}

void drawButton(RenderWindow& window, const Button& b) {
    bool hover = isMouseOver(b, window);

    RectangleShape box(Vector2f(b.Width, b.Height));
    box.setPosition(b.X, b.Y);
    if (hover) {
        box.setFillColor(Color(45, 239, 29));
        box.setOutlineColor(Color(45, 239, 29));
    } 

    else {
        box.setFillColor(Color(234, 239, 29));
        box.setOutlineColor(Color(234, 239, 29));
    }

    box.setOutlineThickness(3);
    window.draw(box);

    Text text(b.label, font, 15);
    text.setFillColor(Color::Black);
    FloatRect bounds = text.getLocalBounds();
    text.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
    text.setPosition(b.X + b.Width / 2.f, b.Y + b.Height / 2.f);
    window.draw(text);
}

void drawTextCentered(RenderWindow& window, const string& s, float y, int size, Color color) {
    Text t(s, font, size);
    t.setFillColor(color);
    FloatRect b = t.getLocalBounds();
    t.setOrigin(b.left + b.width / 2.f, 0);
    t.setPosition(COLS * TILE / 2.f, y);
    window.draw(t);
}

void mainMenu(RenderWindow& window) {
    drawTextCentered(window, "CELESTE", 60, 64, Color(255, 220, 120));
    drawButton(window, btnStart);
    drawButton(window, btnLeaderboard);
    drawButton(window, btnExit);
}

int findPlayer(const string& name) {
    for (int i = 0; i < playerCount; i++) {
        if (players[i].Name == name) {
            return i;
        }
    }
    return -1;
}

void submitName() {
    if (typedName == "") {
        nameMessage = "Name can't be empty";
        return;
    }
    for (int i = 0; i < typedName.size(); i++) {
        if (typedName[i] >= 'A' && typedName[i] <= 'Z') {
            typedName[i] = typedName[i] + 32; // convert to lowercase
        }
    }

    int index = findPlayer(typedName);
    if (index != -1) {
        currentPlayer = index;
        state = "name_exists";
        return;
    }
    if (playerCount >= MAX_PLAYERS) {
        nameMessage = "Leaderboard is full";
        return;
    }

    players[playerCount].Name = typedName;
    players[playerCount].BestScore = 0;
    players[playerCount].StrawberriesCollected = 0;
    players[playerCount].TotalDeaths = 0;
    players[playerCount].RoomsCleared = 0;
    players[playerCount].BestTime = 0;  
    currentPlayer = playerCount;
    playerCount++;

    startNewGame();
    state = "playing";
}

void takeTheName(const Event& event) {
    if (event.type == Event::TextEntered) {
        if (event.text.unicode > 126) return;
        char letter = event.text.unicode;

        if (letter == '\b') {                          // '\b' = Backspace (nafs 8)
            if (typedName.size() > 0) {
                typedName = typedName.substr(0, typedName.size() - 1);
            }
        }
        else if (letter >= ' ' && letter <= '~' && typedName.size() < MAX_NAME_LENGTH) {
            // ' ' (space) = 32  w  '~' = 126
            typedName += letter;
        }
        nameMessage = "";
    }
    else if (event.type == Event::KeyPressed && event.key.code == Keyboard::Enter) {
        submitName();
    }
}

void drawNameEntry(RenderWindow& window) {
    drawTextCentered(window, "Enter your name", 120, 36, Color::White);

    RectangleShape box(Vector2f(320, 50));
    box.setPosition((COLS * TILE - 320) / 2.f, 190);
    box.setFillColor(Color(20, 20, 40));
    box.setOutlineColor(Color(234, 239, 29));
    box.setOutlineThickness(3);
    window.draw(box);

    drawTextCentered(window, typedName + "_", 200, 26, Color::White);

    if (nameMessage != "") {
        drawTextCentered(window, nameMessage, 255, 18, Color(255, 90, 90));
    }

    drawTextCentered(window, "Enter = start    Esc = back", 320, 18, Color(150, 160, 200));
}

void drawNameExists(RenderWindow& window) {
    drawTextCentered(window, "\"" + typedName + "\" is already on the leaderboard", 70, 12, Color::White);

    string oldStats = "Best score: " + to_string(players[currentPlayer].BestScore) +
                      "    Strawberries: " + to_string(players[currentPlayer].StrawberriesCollected) +
                      "    Deaths: " + to_string(players[currentPlayer].TotalDeaths);
    drawTextCentered(window, oldStats, 130, 12, Color(255, 220, 120));

    drawButton(window, btnOverwrite);
    drawButton(window, btnChangeName);

    drawTextCentered(window, "Esc = back to menu", ROWS * TILE - 50, 12, Color(150, 160, 200));
}


bool loadIcons() {
    if (!iconBest.loadFromFile("../assets/icon_best.png")) {
        cout << "Failed to load icon_best.png\n";
        return false;
    }
    if (!iconStrawberry.loadFromFile("../assets/icon_strawberry.png")) {
        cout << "Failed to load icon_strawberry.png\n";
        return false;
    }
    if (!iconDeaths.loadFromFile("../assets/icon_deaths.png")) {
        cout << "Failed to load icon_deaths.png\n";
        return false;
    }
    if (!iconRooms.loadFromFile("../assets/icon_rooms.png")) {
        cout << "Failed to load icon_rooms.png\n";
        return false;
    }
    if (!iconTime.loadFromFile("../assets/icon_time.png")) {
        cout << "Failed to load icon_time.png\n";
        return false;
    }
    return true;
}


bool loadSounds() {
    if (!jumpBuffer.loadFromFile("../assets/jump.wav")) {
        cout << "Failed to load jump.wav\n";
        return false;
    }
    if (!strawberryBuffer.loadFromFile("../assets/Strawberry.wav")) {
        cout << "Failed to load Strawberry.wav\n";
        return false;
    }
    if (!deathBuffer.loadFromFile("../assets/Death.wav")) {
        cout << "Failed to load Death.wav\n";
        return false;
    }
    if (!dashBuffer.loadFromFile("../assets/Dash.wav")) {
        cout << "Failed to load Dash.wav\n";
        return false;
    }
    if (!springBuffer.loadFromFile("../assets/spring.wav")) {
    cout << "Failed to load spring.wav\n";
    return false;
    }
    if (!exitBuffer.loadFromFile("../assets/Nextlevel.wav")) {
    cout << "Failed to load Nextlevel.wav\n";
    return false;
    }
    if (!winBuffer.loadFromFile("../assets/Win.wav")) {
    cout << "Failed to load Win.wav\n";
    return false;
    }

    jumpSound.setBuffer(jumpBuffer);
    strawberrySound.setBuffer(strawberryBuffer);
    deathSound.setBuffer(deathBuffer);
    dashSound.setBuffer(dashBuffer);
    springSound.setBuffer(springBuffer);
    exitSound.setBuffer(exitBuffer);
    winSound.setBuffer(winBuffer);

    // background music
    if (!music.openFromFile("../assets/Music.flac")) {
        cout << "Failed to load Music.flac\n";
        return false;
    }
    music.setLoop(true);      // start again when it ends
    music.setVolume(40);      // 0-100, quieter so the effects can be heard
    music.play();

    return true;
}

// btersem icon b 7agm ICON_SIZE fel makan (x, y)
void drawIcon(RenderWindow& window, Texture& texture, float x, float y) {
    Sprite icon(texture);
    float scale = ICON_SIZE / texture.getSize().x;
    icon.setScale(scale, scale);
    icon.setPosition(x, y);
    window.draw(icon);
}

// zay drawText bas enta elly bt7aded el x (mesh centered)
void drawTextAt(RenderWindow& window, const string& s, float x, float y, int size, Color color) {
    Text t(s, font, size);
    t.setFillColor(color);
    t.setPosition(x, y);
    window.draw(t);
}

void drawLeaderboard(RenderWindow& window) {
    drawTextCentered(window, "LEADERBOARD", 30, 40, Color(255, 220, 120));

    // array feeh el indexes: 0, 1, 2, ...
    int order[MAX_PLAYERS];
    for (int i = 0; i < playerCount; i++) {
        order[i] = i;
    }

    // bubble sort lel indexes 3ala 7asab el BestScore (el akbar el awel)
    for (int i = 0; i < playerCount - 1; i++) {
        for (int j = 0; j < playerCount - 1 - i; j++) {
            if (players[order[j]].BestScore < players[order[j + 1]].BestScore) {
                int temp = order[j];
                order[j] = order[j + 1];
                order[j + 1] = temp;
            }
        }
    }

   float colRank = 110, colName = 160, colBest = 380, colBerry = 480, colDeath = 580, colRooms = 680, colTime = 780;

    // el header: "#" w "Name" kalam, w el ba2y icons
    Color headerColor(150, 160, 200);
    drawTextAt(window, "#",    colRank, 95, 18, headerColor);
    drawTextAt(window, "Name", colName, 95, 18, headerColor);
    drawIcon(window, iconBest,       colBest,  90);
    drawIcon(window, iconStrawberry, colBerry, 90);
    drawIcon(window, iconDeaths,     colDeath, 90);
    drawIcon(window, iconRooms,      colRooms, 90);
    drawIcon(window, iconTime,       colTime,  90);

    // kol player f satr
    for (int i = 0; i < playerCount; i++) {
        int p = order[i];
        float y = 130 + i * 29;
        // el wa2t: "--" law lessa ma5allas4 kol el rooms
    string timeText = "--";
        if (players[p].BestTime > 0) {
        timeText = timer(players[p].BestTime);
        }
        drawTextAt(window, timeText, colTime, y, 20, Color::White);
        drawTextAt(window, to_string(i + 1),                            colRank,  y, 20, Color::White);
        drawTextAt(window, players[p].Name,                             colName,  y, 20, Color::White);
        drawTextAt(window, to_string(players[p].BestScore),             colBest,  y, 20, Color::White);
        drawTextAt(window, to_string(players[p].StrawberriesCollected), colBerry, y, 20, Color::White);
        drawTextAt(window, to_string(players[p].TotalDeaths),           colDeath, y, 20, Color::White);
        drawTextAt(window, to_string(players[p].RoomsCleared),          colRooms, y, 20, Color::White);
    }

    drawTextCentered(window, "Esc = back", 430, 18, Color(150, 160, 200));
}

// Hena el strawberry count at the top right of the game
int countStrawberries() {
int collected = 0; 
    for (int i = 0; i < strawberryCount; i++) {
        if (strawberries[i].IsCollected){
            collected++;
        }
    }
    return collected + bonusStrawberries;
}

// Draws the HUD: deaths and room on the top left, strawberries and score on the top right
void drawHud(RenderWindow& window) {
    float leftX  = TILE + 6;                     // just inside the left wall
    float rightX = (COLS - 1) * TILE - 100;      // just inside the right wall
    float line1Y = TILE + 6;                     // just under the top wall
    float line2Y = line1Y + ICON_SIZE + 4;       // second line, under the first icon
    float gap    = ICON_SIZE + 6;                // space from an icon to its number

    // top left: deaths
    drawIcon(window, iconDeaths, leftX, line1Y);
    drawTextAt(window, to_string(madeline.DeathCount), leftX + gap, line1Y, 20, Color::White);

    // top right: strawberries collected this run
    drawIcon(window, iconStrawberry, rightX, line1Y);
    drawTextAt(window, to_string(countStrawberries()), rightX + gap, line1Y, 20, Color::White);

    // top left, second line: room number (rooms start at 0, so +1)
    drawIcon(window, iconRooms, leftX, line2Y);
    drawTextAt(window, to_string(currentRoom + 1), leftX + gap, line2Y, 20, Color::White);

    // top right, second line: score
    drawIcon(window, iconBest, rightX, line2Y);
    drawTextAt(window, to_string(madeline.Score), rightX + gap, line2Y, 20, Color::White);
    // top center: el speedrun timer
    drawTextCentered(window, timer(runTime), line1Y, 26, Color::White);
    // message after taking a mystery box
    if (mysteryMessageTimer > 0) {
        drawTextCentered(window, mysteryMessage, line2Y + 40, 24, Color(200, 120, 255));
    }
}

// el pause menu: el game mestany wara, w fo2eh shasha soda nos shafafa w el buttons
void drawPauseMenu(RenderWindow& window) {
    // 1) nersem el game w el HUD zay ma homa (mesh bey-update, bas byetrsem)
    rendering(window);
    drawHud(window);

    // 2) mostateel eswed nos shafaf 3ala el shasha kollaha
    RectangleShape overlay(Vector2f(COLS * TILE, ROWS * TILE));
    overlay.setFillColor(Color(0, 0, 0, 150));   // 150 = nos shafaf (0 shafaf khales, 255 mesh shafaf)
    window.draw(overlay);

    // 3) el title w el buttons
    drawTextCentered(window, "PAUSED", 90, 48, Color(255, 220, 120));
    drawButton(window, btnResume);
    drawButton(window, btnRestart);
    drawButton(window, btnMainMenu);
    drawTextCentered(window, "Tab = resume    Esc = main menu", BTN_Y + 220, 18, Color(150, 160, 200));
}
// el winning screen: btzhar lama el player y5allas kol el rooms
void drawWinScreen(RenderWindow& window) {
    float centerX = COLS * TILE / 2.f;

    drawTextCentered(window, "YOU WIN!", 60, 64, Color(255, 220, 120));
    drawTextCentered(window, "Well done, " + players[currentPlayer].Name + "!", 150, 26, Color::White);

    // el stats bta3et el game da: kol wa7da icon w ganbaha el rakam
    float statsY = 210;
    float gap = ICON_SIZE + 8;   // el masafa ben el icon w el rakam

    drawIcon(window, iconStrawberry, centerX - 200, statsY);
    drawTextAt(window, to_string(countStrawberries()), centerX - 200 + gap, statsY, 22, Color::White);

    drawIcon(window, iconDeaths, centerX - 50, statsY);
    drawTextAt(window, to_string(madeline.DeathCount), centerX - 50 + gap, statsY, 22, Color::White);

    drawIcon(window, iconBest, centerX + 100, statsY);
    drawTextAt(window, to_string(players[currentPlayer].BestScore), centerX + 100 + gap, statsY, 22, Color::White);
    // el wa2t elly 5allas feeh
    drawTextCentered(window, "Time: " + timer(runTime), 260, 30, Color(255, 220, 120));
    // label badal el buttons
    drawTextCentered(window, "Press Enter to see the leaderboard", 320, 22, Color(150, 160, 200));
}

void handleDash(float dt) {
    bool shiftPressed = Keyboard::isKeyPressed(Keyboard::LShift);
    if (shiftPressed && !shiftWasPressed) {
        if (madeline.CanDash && !madeline.IsDashing) {

            madeline.DashDirX = 0;
            madeline.DashDirY = 0;

            if (Keyboard::isKeyPressed(Keyboard::D))
                madeline.DashDirX = 1;

            else if (Keyboard::isKeyPressed(Keyboard::A))
                madeline.DashDirX = -1;

            if (Keyboard::isKeyPressed(Keyboard::W))
                madeline.DashDirY = -1;

            if (Keyboard::isKeyPressed(Keyboard::S))
                madeline.DashDirY = 1;

            
            if (madeline.DashDirX == 0 &&
                madeline.DashDirY == 0) {
                madeline.DashDirX = madeline.FacingDirX;
            }

            // unit vector
            float length = sqrt(
                madeline.DashDirX * madeline.DashDirX +
                madeline.DashDirY * madeline.DashDirY
            );

            madeline.DashDirX /= length;
            madeline.DashDirY /= length;

            madeline.DashTimer = DASH_DURATION;
            madeline.IsDashing = true;
            madeline.CanDash = false;
            dashSound.play();
        }
    }
    shiftWasPressed = shiftPressed;
    if (madeline.IsDashing) {
        madeline.VelocityX = madeline.DashDirX * 700;
        madeline.VelocityY = madeline.DashDirY * 700;

        madeline.DashTimer -= dt;

        if (madeline.DashTimer <= 0) {
            madeline.IsDashing = false;

            madeline.VelocityX = 0;
            madeline.VelocityY = 0;
        }
    }
}

void resetCrumbles() {
    for (int i = 0; i < crumbleCount; i++) {
        crumbles[i].State = 0;
        crumbles[i].Timer = 0;
        int r = crumbles[i].Y / TILE;
        int c = crumbles[i].X / TILE;
        rooms[crumbles[i].RoomID].Grid[r][c] = 'X';   // solid again
    }
}

void handleCrumblePlatforms() {
    for (int i = 0; i < crumbleCount; i++) {
        if (crumbles[i].RoomID != currentRoom) continue;
        //asamy el blockat
        float px = crumbles[i].X;
        float py = crumbles[i].Y;
        int r = py / TILE;
        int c = px / TILE;

        // STATE 0 (lesa thabt mkano ): Madeline lesa mw2fsh 3leh
        if (crumbles[i].State == 0) {
            bool standingOn = madeline.IsOnGround
                           && madeline.X + madeline.width > px
                           && madeline.X < px + TILE
                           && fabs(madeline.Y + madeline.height - py) < 2;   // her feet are on its top
            if (standingOn) {
                crumbles[i].State = 1;
                crumbles[i].Timer = CRUMBLE_SHAKE_TIME;
            }
        }
        // STATE 1 (bythz): el block bythz w byghz m3 eltimer 3shan y5tfy
        else if (crumbles[i].State == 1) {
            crumbles[i].Timer--;
            if (crumbles[i].Timer <= 0) {
                crumbles[i].State = 2;
                crumbles[i].Timer = CRUMBLE_RESPAWN_TIME;
                rooms[currentRoom].Grid[r][c] = '.';   // empty tile = hole, not solid anymore
            }
        }
        // STATE 2 (el 7ofra): el block e5tfa w eltimer byrg3 tany w el deathes btzeed 1
        else if (crumbles[i].State == 2) {
            // shrot el moot
            if (py >= (ROWS - 1) * TILE && touches(px, py)
                && madeline.Y + madeline.height > py + TILE / 2) {
                spawnDeathParticles(madeline.X, madeline.Y);
                deathSound.play();
                respawnPlayer(currentRoom);
            }

            crumbles[i].Timer--;
        
            if (crumbles[i].Timer <= 0 && !touches(px, py)) {
                crumbles[i].State = 0;
                rooms[currentRoom].Grid[r][c] = 'X';
            }
        }
    }
}
// turns on every drop at (x, y) with a random speed, so they spray out
void spawnDeathParticles(float x, float y) {
for (int i = 0; i < MAX_PARTICLES; i++) {
    particles[i].X = x + madeline.width / 2;
    particles[i].Y = y + madeline.height / 2;

    particles[i].VelocityX = rand() % 401 - 200;
    particles[i].VelocityY = - (rand() % 301) - 100;
    
    particles[i].Life = 0.5 + (rand() % 50) / 100.0;
    particles[i].IsActive = true;
    }
}
// moves every active drop: gravity, position, and counting down its life
void updateParticles(float dt) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!particles[i].IsActive) continue;          // skip drops that are off
        //the dt which is the frame betet7arak 1/60 seconds per frame so we use that in our movements
        particles[i].VelocityY += 900 * dt;            // gravity pulls it down a bit more each frame
        particles[i].X += particles[i].VelocityX * dt; // move sideways by this frame's share
        particles[i].Y += particles[i].VelocityY * dt; // move up/down by this frame's share

        particles[i].Life -= dt;                       // this frame's time is used up
        if (particles[i].Life <= 0) {
            particles[i].IsActive = false;             // time's up: this drop disappears
        }
    }
}
// draws every active drop as a small red square
void drawParticles(RenderWindow& window) {
    RectangleShape drop(Vector2f(4, 4));          // one 4x4 square, reused for every drop
    drop.setFillColor(Color(170, 0, 0));          // dark blood red

    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!particles[i].IsActive) continue;     // skip drops that are off
        drop.setPosition(particles[i].X, particles[i].Y);   // move the square to this drop
        window.draw(drop);                                  // draw it there
    }
}

// Stamina Bar

void drawStaminaBar(RenderWindow& window) {
    // only show it while climbing
    if (!madeline.IsClimbing || madeline.IsDashing) return;

    const float barW = 32;
    const float barH = 5;

    // centered above her head
    float x = madeline.X + madeline.width / 2.f - barW / 2.f;
    float y = madeline.Y - 10;

    float fraction = madeline.Stamina / MAX_STAMINA;   // 1 = full, 0 = empty

    // dark background
    RectangleShape back(Vector2f(barW, barH));
    back.setPosition(x, y);
    back.setFillColor(Color(20, 20, 40));
    back.setOutlineColor(Color::Black);
    back.setOutlineThickness(1);
    window.draw(back);

    // colored part, shrinks as stamina drains
    RectangleShape fill(Vector2f(barW * fraction, barH));
    fill.setPosition(x, y);
    if (fraction > 0.5f)       fill.setFillColor(Color(45, 239, 29));   // green
    else if (fraction > 0.25f) fill.setFillColor(Color(234, 239, 29));  // yellow
    else                       fill.setFillColor(Color(230, 40, 40));   // red
    window.draw(fill);
}

// bt7awel el sawany le shakl "m:ss.cc" (minutes : seconds . centiseconds)
string timer(float seconds) {
    int total = seconds * 100;          // el wa2t kollo b-el centiseconds (1/100 sanya)
    int minutes = total / 6000;         // 6000 centiseconds = 1 minute
    int secs = (total / 100) % 60;      // el sawany elly fadla ba3d el minutes
    int cs = total % 100;               // el centiseconds elly fadla

    string result = to_string(minutes) + ":";
    if (secs < 10) result += "0";       // 5 -> "05"
    result += to_string(secs) + ".";
    if (cs < 10) result += "0";         // 7 -> "07"
    result += to_string(cs);
    return result;
}

void savePlayers(){
    ofstream file(SAVE_FILE) ; 
    if (!file){
        cout << "failed to save players.txt" ; 
        return ; 
    }

    for(int i = 0 ; i < playerCount ; i++){
        file << players[i].Name << '\n' ; 
        file << players[i].BestScore << " " << players[i].StrawberriesCollected << " " 
        << players[i].TotalDeaths << " " << players[i].RoomsCleared << " " << players[i].BestTime << '\n' ; 
    }
}


void loadPlayers() { 
    ifstream file(SAVE_FILE) ; 
    if(!file){
        cout << "No Saved files found ... Using default players " ; 
        return ; 
    }
    int count = 0 ; 
    PlayerRecord p ; 
    while(count < MAX_PLAYERS && getline(file , p.Name)){
        file >> p.BestScore >> p.StrawberriesCollected >> p.TotalDeaths >> p.RoomsCleared 
        >> p.BestTime ;
        if(!file) break ; 
        file.ignore(1000 , '\n') ; 
        players[count] = p ;
        count++ ;  
    }
   if (count > 0) playerCount = count ; 
}
void saveRoomGrid(int room){
    ofstream file("../assets/room" + to_string(room) + ".txt") ; 
    if (!file){
        cout << "failed to save room " << room << ".txt\n" ; 
        return ; 
    }
    for(int r = 0 ; r < ROWS ; r++){
        for(int c = 0 ; c < COLS ; c++ ){
            file << rooms[room].Grid[r][c] ; 
        }
        file << '\n' ; 
    }

}



void loadRoomGrid(int room){
      ifstream file("../assets/room" + to_string(room) + ".txt");
    if (!file) {
        saveRoomGrid(room);
        return;
    }
    RoomMap temp ; 
    temp.RoomID = room ; 
    bool hasSpawn = false ; 
    string line ; 
    for(int r = 0 ; r < ROWS ; r++){
        if(!getline(file , line) || line.size() < COLS){
             cout << "room" << room << ".txt: line " << r + 1 << " is missing or too short\n";
            return;
        
    }
   for(int c = 0 ; c < COLS ; c++){
    temp.Grid[r][c] = line[c] ; 
    if(line[c] == 'P'){
        temp.SpawnX = c * TILE ; 
        temp.SpawnY = r * TILE ; 
        hasSpawn = true ; 
    }
   }
}
if(!hasSpawn){
    cout << "room" << room << ".txt has no spawn (P) \n " ; 
    return ; 
}
rooms[room] = temp ; 
}

void handleVerticalInput(float dt) {
    const float gravity = 900;

    int ceilingRow = (int)floor(madeline.Y / TILE);
    int leftCol = madeline.X / TILE;
    int rightCol = (madeline.X + madeline.width - 1) / TILE;

    bool hasCeilingAbove =
        isSolid(ceilingRow, leftCol) ||
        isSolid(ceilingRow, rightCol);

    bool wantsToClimb =
        madeline.IsTouchingWall &&
        Keyboard::isKeyPressed(Keyboard::W) &&
        !hasCeilingAbove;

    if (wantsToClimb && madeline.Stamina > 0) {
        madeline.IsClimbing = true;
        madeline.VelocityY = -150;

        madeline.Stamina -= STAMINA_DRAIN * dt;

        if (madeline.Stamina < 0)
            madeline.Stamina = 0;
    }
    
    else {
        // she just let go of W: stop moving up
        if (madeline.IsClimbing && !Keyboard::isKeyPressed(Keyboard::W)) {
            madeline.VelocityY = 0;
        }
        madeline.IsClimbing = false;

        // Jumping
        if ((Keyboard::isKeyPressed(Keyboard::W) ||
             Keyboard::isKeyPressed(Keyboard::Space)) &&
             madeline.IsOnGround) {
            madeline.VelocityY = -435;
            jumpSound.play();
        }

        // Gravity
        madeline.VelocityY += gravity * dt;
    }
}


// mystery box: when Madeline touches it, we pick a random result
void handleMysteryBoxes(float dt) {
    // count down the message timer
    if (mysteryMessageTimer > 0) mysteryMessageTimer -= dt;

    for (int i = 0; i < mysteryCount; i++) {
        if (mysteryBoxes[i].RoomID != currentRoom) continue;
        if (mysteryBoxes[i].IsCollected) continue;
        if (!touches(mysteryBoxes[i].X, mysteryBoxes[i].Y)) continue;

        mysteryBoxes[i].IsCollected = true;   // it never comes back
        int result = rand() % 3;              // 0, 1 or 2

        if (result == 0) {
            // result 0: acts like a strawberry
            bonusStrawberries++;
            players[currentPlayer].StrawberriesCollected += 1;
            madeline.Score += 100;
            players[currentPlayer].BestScore = max(players[currentPlayer].BestScore, madeline.Score);
            strawberrySound.play();
            mysteryMessage = "Strawberry! +100";
        }
        else if (result == 1) {
            // result 1:madeline dies and goes back to the start
            mysteryMessage = "Unlucky! You died";
            spawnDeathParticles(madeline.X, madeline.Y);   // blood drops, like the other deaths
            deathSound.play();
            respawnPlayer(currentRoom);   // this already adds +1 death and returns her to the start
        }
        else {
            // result 2: bonus points
            madeline.Score += MYSTERY_POINTS;
            players[currentPlayer].BestScore = max(players[currentPlayer].BestScore, madeline.Score);
            strawberrySound.play();
            mysteryMessage = "Bonus! +" + to_string(MYSTERY_POINTS) + " points";
        }
        mysteryMessageTimer = 1.5f;   // show the message for 1.5 seconds
    }
}