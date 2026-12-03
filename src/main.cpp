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
    float width, height;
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
    int PointsValue = 100;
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
int strawberryCount = 0;
int crystalCount = 0;
RoomMap rooms[NUM_ROOMS];
Strawberry strawberries[MAX_STRAWBERRIES];
DashCrystal crystals[MAX_CRYSTALS];
Madeline madeline;
int currentRoom = 0;
Texture redTexture;
Texture blueTexture;
Sprite madelineSprite;
Texture atlasTexture ;
Sprite tileSprite ; 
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
//=======RocksSprites========
IntRect rockTiles[16] = {
    IntRect(48, 0,8,8),  //  0 alone
    IntRect(56, 0,8,8),  //  1 up               (bottom of a pillar)
    IntRect(48,16,8,8),  //  2 down             (top of a pillar)
    IntRect(56,16,8,8),  //  3 up+down          (middle of a pillar)
    IntRect(64, 0,8,8),  //  4 left             (right end of a platform)
    IntRect(72, 0,8,8),  //  5 up+left          (bottom-right corner)
    IntRect(64,16,8,8),  //  6 down+left        (top-right corner)
    IntRect(72,16,8,8),  //  7 up+down+left     (room's RIGHT wall)
    IntRect(48, 8,8,8),  //  8 right            (left end of a platform)
    IntRect(56, 8,8,8),  //  9 up+right         (bottom-left corner)
    IntRect(48,24,8,8),  // 10 down+right       (top-left corner)
    IntRect(56,24,8,8),  // 11 up+down+right    (room's LEFT wall)
    IntRect(64, 8,8,8),  // 12 left+right       (middle of a platform)
    IntRect(72, 8,8,8),  // 13 up+left+right    (roof underside)
    IntRect(64,24,8,8),  // 14 down+left+right  (snowy floor top)
    IntRect(72,24,8,8)   // 15 all four         (inside the rock)
};

//=======FUNCTIONS=========
bool loadMadelineImages();
bool loadTileAtlas();
void setMadelineColor(bool isBlue);
void initRooms();
void checkIsOnGround();
void checkIsOnGround();
void initObjects();
void startNewGame();
void loadRoom (int roomID);
void rendering(RenderWindow& window);
void renderRoomAndHUD(RenderWindow& window);
void loadRoomAndRespawn(int roomIndex);
char getTileAt(int x, int y);
bool isRockAt(int r, int c);
bool touches(float x, float y);
bool isSolid(int x, int y);
void updateMovement(float dt);
void handleWallCollisions();
void handleVerticalCollisions();
void handleWallCollisions();
void handleVerticalCollisions();
void handleDash();
void handleSpringsAndCrystals();
void handleHazardsStrawberriesAndExit();
void respawnPlayer(int roomID);
void updateRanking(const string& name);
void updateAnimation(float dt) ;
int main() {
    RenderWindow window(VideoMode(COLS * TILE, ROWS * TILE), "Celeste"); 
    window.setFramerateLimit(60);
    initRooms();
    initObjects();

    if (!loadMadelineImages()){
        cin.get();
        return 1;
    }
    if (!loadTileAtlas()) {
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
        }
        
        updateMovement(dt);
        updateAnimation(dt);
        handleSpringsAndCrystals();
        handleHazardsStrawberriesAndExit();

        window.clear(Color(30, 30, 60));
        rendering(window);
        window.display();
    }
    return 0;
}

bool loadMadelineImages() {
    redTexture.loadFromFile("../assets/TEXTURE_ATLAS.png");
    blueTexture.loadFromFile("../assets/madeline_blue.png");

    if (!redTexture.loadFromFile("../assets/TEXTURE_ATLAS.png")) {
        cout << "Failed to load TEXTURE_ATLAS.png\n";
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
bool loadTileAtlas() {
    if (!atlasTexture.loadFromFile("../assets/TEXTURE_ATLAS.png")) {
        cout << "Failed to load TEXTURE_ATLAS.png\n";
        return false;
    }
    tileSprite.setTexture(atlasTexture);
    tileSprite.setScale(4, 4);   // 8px tile -> 32px TILE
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
        "#.P..C...B...^^^.......#",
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
            }
        }
    }
}

void startNewGame(){
    loadRoom(0);
    madeline.DeathCount = 0;
    madeline.Score = 0;
}

void loadRoom (int roomID) {
    currentRoom = roomID;
    madeline.X = rooms[roomID].SpawnX;
    madeline.Y = rooms[roomID].SpawnY;
    // Hena ba7seb el size bta3 madeline 3ashan n3raf el collision w el rendering
    madeline.width = madelineSprite.getGlobalBounds().width;
    madeline.height = madelineSprite.getGlobalBounds().height;
    madeline.VelocityX = 0;
    madeline.VelocityY = 0;
    madeline.DashTimer = 0;
    madeline.FacingDirX = 1; 
    madeline.FacingDirY = 0;
    //madeline.DeathCount = 0; momken neraga3o law 3ayzeen el yeb2a fi deathcount per room
    madeline.Score = 0; //per room
    madeline.CanDash = true;
    madeline.IsDashing = false;
}

void rendering(RenderWindow& window){
    //render Room
    RectangleShape tile(Vector2f(TILE, TILE));
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            char currentTileChar = getTileAt(r, c);
            if (currentTileChar == '#') {
                int index = 0;
                if (isRockAt(r - 1, c)) index += 1;   // up
                if (isRockAt(r + 1, c)) index += 2;   // down
                if (isRockAt(r, c - 1)) index += 4;   // left
                if (isRockAt(r, c + 1)) index += 8;   // right
                tileSprite.setTextureRect(rockTiles[index]);

                // inner corners: replace the tile picked above when a diagonal is empty
                if (index == 15) {
                    if      (!isRockAt(r - 1, c - 1)) tileSprite.setTextureRect(IntRect(48,32,8,8));
                    else if (!isRockAt(r - 1, c + 1)) tileSprite.setTextureRect(IntRect(56,32,8,8));
                    else if (!isRockAt(r + 1, c - 1)) tileSprite.setTextureRect(IntRect(64,32,8,8));
                    else if (!isRockAt(r + 1, c + 1)) tileSprite.setTextureRect(IntRect(72,32,8,8));
                }

                tileSprite.setPosition(c * TILE, r * TILE);
                window.draw(tileSprite);
                continue;
            }
            else if (currentTileChar == '^') {
                tile.setFillColor(Color(255, 0, 0)); // spikes
            } 
            else if (currentTileChar == 'S') {
                tile.setFillColor(Color(0, 255, 0)); // spring
            } 
            else if (currentTileChar == 'E') {
                tile.setFillColor(Color(0, 0, 255)); // exit
            } 
            else {
                continue; // empty space
            }
            tile.setPosition(c * TILE, r * TILE);
            window.draw(tile);
        }
    }

    //render srawberries
    CircleShape berry(TILE / 3);
    berry.setFillColor(Color::Red);
    for (int i = 0; i < strawberryCount; i++) {
        if (strawberries[i].RoomID != currentRoom) continue;
        if (strawberries[i].IsCollected) continue;
        berry.setPosition(strawberries[i].X + 5, strawberries[i].Y + 5);
        window.draw(berry);
    }

    //render dash crystals
    RectangleShape gem(Vector2f(TILE / 2, TILE / 2));
    gem.setRotation(45);
    for (int i = 0; i < crystalCount; i++) {
        if (crystals[i].RoomID != currentRoom) continue;

        if (crystals[i].IsActive) {
            gem.setFillColor(Color::Green);
        }
        else {
            gem.setFillColor(Color(0, 255, 0, 60));     // faded while it respawns
        }
        gem.setPosition(crystals[i].X + TILE / 2, crystals[i].Y + 4);
        window.draw(gem);
    }

   IntRect rect;
if (madeline.IsDashing) {
    madelineSprite.setTexture(blueTexture, true);   // true = show the whole blue image
    rect = madelineSprite.getTextureRect();
} else {
    madelineSprite.setTexture(redTexture);
    if (isRunning) rect = IntRect(runX[animFrame], FRAME_TOP, runW[animFrame], FRAME_H);
    else           rect = IntRect(IDLE_X, FRAME_TOP, IDLE_W, FRAME_H);
    madelineSprite.setTextureRect(rect);
}

float scale = static_cast<float>(TILE) / rect.height;
madelineSprite.setOrigin(rect.width / 2.f, rect.height);         // pivot at her feet, centered
madelineSprite.setScale(scale * madeline.FacingDirX, scale);     // -1 flips her to face left
madelineSprite.setPosition(madeline.X + TILE / 2.f, madeline.Y + TILE);

window.draw(madelineSprite);
}

char getTileAt(int x, int y){
    char currentTileChar = rooms[currentRoom].Grid[x][y];
    return currentTileChar;
}
bool isRockAt(int r, int c) {
    if (r < 0 || r >= ROWS || c < 0 || c >= COLS) return true;
    return getTileAt(r, c) == '#';
}
// 3amalt changes baseeta 3lshan el collision yb2a 3ala asas el size bta3 madeline msh 3ala asas el tile size
bool touches(float x, float y) {
    return madeline.X < x + TILE && madeline.X + madeline.width > x &&
           madeline.Y < y + TILE && madeline.Y + madeline.height > y;
}

bool isSolid(int x, int y){
    if (getTileAt(x, y) == '#'){
        return true;
    }
    return false;
}

void updateMovement(float dt) {
    const float gravity = 0; //test m5aleeha zero l7ad ma ne3mel el collision resolution

    madeline.VelocityX = 0;
    checkIsOnGround();
    checkIsOnGround();
    
    //Reading Input

    if (Keyboard::isKeyPressed(Keyboard::A)) {
        madeline.VelocityX = -200;
    }
    if (Keyboard::isKeyPressed(Keyboard::D))
    {
        madeline.VelocityX = 200;
    }

    if (Keyboard::isKeyPressed(Keyboard::Space) && madeline.IsOnGround) {
        madeline.VelocityY = -435;
        madeline.VelocityY = -435;
    }
    
    madeline.VelocityY += gravity * dt;
    
    // Updating the X position after taking user's input

    
    // Updating the X position after taking user's input

    madeline.X += madeline.VelocityX * dt;

    // Checking if the X position collides with anything and handling it

    handleWallCollisions();

    // Updating the Y position after taking user's input


    // Checking if the X position collides with anything and handling it

    handleWallCollisions();

    // Updating the Y position after taking user's input

    madeline.Y += madeline.VelocityY * dt;

    // Checking if madeline is on ground and if the Y position collides with anything and handling it
    // Checking if madeline is on ground and if the Y position collides with anything and handling it

    checkIsOnGround();
    handleVerticalCollisions();
    checkIsOnGround();
    handleVerticalCollisions();
    
    // Updating madeline.IsOnGround after the last position in this frame

    checkIsOnGround();
    // Updating madeline.IsOnGround after the last position in this frame

    checkIsOnGround();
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

    //lesa fadel handling el springs
}
void handleHazardsStrawberriesAndExit(){
    //handling strawberries
    for (int i = 0; i < strawberryCount; i++) {
        if (touches(strawberries[i].X, strawberries[i].Y) && strawberries[i].RoomID == currentRoom && !strawberries[i].IsCollected) {
            strawberries[i].IsCollected = true;
            madeline.Score += strawberries[i].PointsValue;
        }
    }
    //lesa fadel el hazard collision (spikes), w el room transition aw el exit w momken n2asem
    //w n5ally kol wa7da function 3ashan yeb2a andaf azon
}

void respawnPlayer(int roomID){
    madeline.X = rooms[roomID].SpawnX;
    madeline.Y = rooms[roomID].SpawnY;
    madeline.VelocityX = 0;
    madeline.VelocityY = 0;
    madeline.DashTimer = 0;
    madeline.FacingDirX = 1; 
    madeline.FacingDirY = 0;

    madeline.DeathCount += 1;

    madeline.CanDash = true;
    madeline.IsDashing = false;
}


void updateAnimation(float dt) {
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

void checkIsOnGround(bool& x) {
    // Getting all the variables we need to check if she is grounded or not

    float bottom = madeline.Y + madeline.height;
    int row = bottom / TILE;
    int leftCol = madeline.X / TILE;
    int rightCol = (madeline.X + madeline.width - 1) / TILE;

    // Checks if she is outside the grid or if she is touching the ground

    if (row < 0 || row >= ROWS || leftCol < 0 || leftCol >= COLS 
        || rightCol < 0 || rightCol >= COLS || isSolid(row, leftCol) || isSolid(row, rightCol)) {
        madeline.IsOnGround = true;
        madeline.IsOnGround = true;
    }
    else {
        madeline.IsOnGround = false;
    }
}

void handleWallCollisions() {

    // Handling right wall collisions (Vx > 0)

    if(madeline.VelocityX > 0) {
        int Col = (madeline.X + madeline.width) / TILE;

        int topRow = madeline.Y / TILE;
        int bottomRow = (madeline.Y + madeline.height - 1) / TILE;

        if(isSolid(topRow, Col) || isSolid(bottomRow, Col)) {
            madeline.X = Col * TILE - madeline.width;
            madeline.VelocityX = 0;
        }
    }


    // Handling left wall collisions (Vx < 0)

    else if (madeline.VelocityX < 0) {
        int Col = madeline.X / TILE;
        
        int topRow = madeline.Y / TILE;
        int bottomRow = (madeline.Y + madeline.height - 1) / TILE;

        if (isSolid(topRow, Col) || isSolid(bottomRow, Col)) {
            madeline.X = (Col + 1) * TILE;
            madeline.VelocityX = 0;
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
        int row = madeline.Y / TILE;
        int leftCol = madeline.X / TILE;
        int rightCol = (madeline.X + madeline.width - 1) / TILE;

        if (isSolid(row, leftCol) || isSolid(row, rightCol)) {
            float tileBottom = (row + 1) * TILE;

            madeline.Y = tileBottom;
            madeline.VelocityY = 0;
        }
    }
}
        madeline.IsOnGround = false;
    }
}

void handleWallCollisions() {

    // Handling right wall collisions (Vx > 0)

    if(madeline.VelocityX > 0) {
        int Col = (madeline.X + madeline.width) / TILE;

        int topRow = madeline.Y / TILE;
        int bottomRow = (madeline.Y + madeline.height - 1) / TILE;

        if(isSolid(topRow, Col) || isSolid(bottomRow, Col)) {
            madeline.X = Col * TILE - madeline.width;
            madeline.VelocityX = 0;
        }
    }


    // Handling left wall collisions (Vx < 0)

    else if (madeline.VelocityX < 0) {
        int Col = madeline.X / TILE;
        
        int topRow = madeline.Y / TILE;
        int bottomRow = (madeline.Y + madeline.height - 1) / TILE;

        if (isSolid(topRow, Col) || isSolid(bottomRow, Col)) {
            madeline.X = (Col + 1) * TILE;
            madeline.VelocityX = 0;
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
        int row = madeline.Y / TILE;
        int leftCol = madeline.X / TILE;
        int rightCol = (madeline.X + madeline.width - 1) / TILE;

        if (isSolid(row, leftCol) || isSolid(row, rightCol)) {
            float tileBottom = (row + 1) * TILE;

            madeline.Y = tileBottom;
            madeline.VelocityY = 0;
        }
    }
}