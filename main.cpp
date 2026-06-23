#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <cstdlib>
#include <ctime>
#include <string>
using namespace std;

// ================= CONSTANTS =================
const int W = 900;
const int H = 600;

const int MAX_BULLETS = 120;
const int MAX_EGGS    = 120;
const int MAX_HENS    = 80;

// ================= GAME STATE =================
enum GameState {
    MENU,
    INSTRUCTIONS,
    PLAYING,
    BOSS_FIGHT,
    LEVEL_COMPLETE,
    PAUSED,
    GAME_OVER
};

// ================= UTIL =================
float clampf(float v,float lo,float hi){
    if(v<lo) return lo;
    if(v>hi) return hi;
    return v;
}

bool hit(float x1,float y1,float w1,float h1,
         float x2,float y2,float w2,float h2){
    return !(x1>x2+w2 || x1+w1<x2 || y1>y2+h2 || y1+h1<y2);
}

// ================= BULLETS =================
bool bulletAlive[MAX_BULLETS];
float bx[MAX_BULLETS], by[MAX_BULLETS];

void resetBullets(){
    for(int i=0;i<MAX_BULLETS;i++) 
    bulletAlive[i]=false;
}

void fire(float x,float y){
    for(int i=0;i<MAX_BULLETS;i++)
        if(!bulletAlive[i]){
            bulletAlive[i]=true;
            bx[i]=x; by[i]=y;
            return;
        }
}

// ================= EGGS =================
bool eggAlive[MAX_EGGS];
float ex[MAX_EGGS], ey[MAX_EGGS];

void resetEggs(){
    for(int i=0;i<MAX_EGGS;i++) 
    eggAlive[i]=false;
}

void dropEgg(float x,float y){
    for(int i=0;i<MAX_EGGS;i++)
        if(!eggAlive[i]){
            eggAlive[i]=true;
            ex[i]=x; ey[i]=y;
            return;
        }
}

// ================= HENS =================
bool henAlive[MAX_HENS];
float hx[MAX_HENS], hy[MAX_HENS], hspd[MAX_HENS];
int hensLeft=0;

void spawnLevel(int level){
    int count=(level==1?30:level==2?45:50);
    float speed=(level==1?70.f:level==2?95.f:110.f);
    hensLeft=count;

    for(int i=0;i<count;i++){
        henAlive[i]=true;
        hx[i]=60+rand()%(W-120);
        hy[i]=-(rand()%500);
        hspd[i]=speed;
    }
    for(int i=count;i<MAX_HENS;i++) 
    henAlive[i]=false;
}

// ================= BOSS =================
bool bossAlive=false;
float bossX=0, bossY=0, bossVX=120;
int bossHP=0;
const int BOSS_MAX_HP=130;

void spawnBoss(){
    bossAlive=true;
    bossHP=BOSS_MAX_HP;
    bossX=W/2.f;
    bossY=120.f;
    bossVX=120.f;
}

// ================= DRAW HEN =================
void drawHen(sf::RenderWindow& win,float x,float y,float s,sf::Color c){
    sf::CircleShape body(12*s);
    body.setFillColor(c);
    body.setPosition({x-12*s,y-12*s});

    sf::CircleShape head(6*s);
    head.setFillColor(c);
    head.setPosition({x-6*s,y-24*s});

    sf::CircleShape wing(10*s);
    wing.setFillColor(c);
    wing.setScale({1.3f,0.5f});
    wing.setPosition({x-28*s,y-8*s}); 
    win.draw(wing);
    wing.setPosition({x+4*s ,y-8*s}); 
    win.draw(wing);
    win.draw(body);
    win.draw(head);
}
                                       // ================= MAIN =================
int main(){
    srand((unsigned)time(nullptr));

    sf::RenderWindow window(sf::VideoMode({W,H}),"Clash of Clucks");
    window.setFramerateLimit(60);

    sf::Font font;
    if(!font.openFromFile("arial.ttf")) return -1;

    sf::Text title(font, "CLASH OF CLUCKS", 52);
    title.setFillColor(sf::Color::Yellow);
    title.setPosition({250,120});

    sf::Text menuText(font,"",24);
    menuText.setPosition({300,260});

    sf::Text infoText(font,"",24);
    infoText.setPosition({220,200});

    sf::Text hud(font,"",20);
    hud.setPosition({10,10});

    sf::Text center(font,"",34);
    center.setFillColor(sf::Color::Yellow);
    center.setPosition({180,210});

    // ===== AUDIO =====
    sf::Music bg;
    if(bg.openFromFile("music.wav")){
        bg.setLooping(true);
        bg.setVolume(40);
        bg.play();
    }

    sf::SoundBuffer shootBuf;
    shootBuf.loadFromFile("shoot.wav");
    sf::Sound shoot(shootBuf);

    float px=W/2, py=H-70;
    int health=100, score=0, level=1;
    GameState state=MENU;

    bool pHeld=false, rHeld=false;

    resetBullets();
    resetEggs();

    sf::Clock clock;
    float cooldown=0;

    // ================= GAME LOOP =================
    while(window.isOpen()){
        while(const auto ev=window.pollEvent())
            if(ev->is<sf::Event::Closed>()) window.close();

        float dt=clock.restart().asSeconds();
        if(dt>0.05f) dt=0.05f;

        // ===== MENU =====
        if(state==MENU){
            
            menuText.setString("1 - Start Game\n2 - Instructions\n3 - Exit");
            menuText.setCharacterSize(28);   // increase/decrease as you like
            // TEXT COLOR
            menuText.setFillColor(sf::Color::Blue);   // or any color
            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Num1)){
                level=1; score=0; health=100;
                px=W/2; py=H-70;
                resetBullets(); resetEggs();
                bossAlive=false;
                spawnLevel(level);
                state=PLAYING;
            }
            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Num2))
                state=INSTRUCTIONS;
            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Num3))
                window.close();

            window.clear();
            window.draw(title);
            window.draw(menuText);
            window.display();
            continue;
        }

        // ===== INSTRUCTIONS =====
        if(state==INSTRUCTIONS){
            infoText.setString
            (
            "1. Press Right Arrow-Key to move right..\n"
                "------------------------------------\n"
            "2. Press Left Arrow-Key to move left..\n"
                "------------------------------------\n"
            "3. Press Space Key for Player's fire.. \n" 
                "------------------------------------\n"
            "4. Press Up Arrow Key to  move Upside\n"
                "------------------------------------\n"
            "5. Press Down Arrow Key to move downside\n"
                "------------------------------------\n"
            "6. Press P to Pause\n"
                "------------------------------------\n"
            "7. Press R to Resume\n"
                "------------------------------------\n"
            "8. Press 0 to go back\n"
            );
             infoText.setCharacterSize(18);   // increase/decrease as you like

            // TEXT COLOR
            infoText.setFillColor(sf::Color::Green);   // or any color
            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Num0))
                state=MENU;

            window.clear();
            window.draw(title);
            window.draw(infoText);
            window.display();
            continue;
        }

        // ===== PAUSE / RESUME =====
        if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::P))
        {
            if(!pHeld && (state==PLAYING || state==BOSS_FIGHT))
            {
                state=PAUSED; pHeld=true;
            }
        } else pHeld=false;

        if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::R))
        {
            if(!rHeld && state==PAUSED)
            {
                state=PLAYING; rHeld=true;
            }
        } else rHeld=false;

        // ===== UPDATE =====
        if(state==PLAYING || state==BOSS_FIGHT){

            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))  px-=420*dt;
            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) px+=420*dt;
            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up))    py-=420*dt;
            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down))  py+=420*dt;

            px=clampf(px,30,W-30);
            py=clampf(py,60,H-40);

            cooldown-=dt;
            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space) && cooldown<=0)
            {
                fire(px,py);
                shoot.play();
                cooldown=0.12f;
            }
            // bullets
            for(int b=0;b<MAX_BULLETS;b++)
                if(bulletAlive[b])
                {
                    by[b]-=900*dt;
                if(by[b]<-20) 
                    bulletAlive[b]=false;
                }
            // eggs
            for(int e=0;e<MAX_EGGS;e++)
                if(eggAlive[e])
                {
                    ey[e]+=300*dt;
                    if(hit(px-25,py,50,22,ex[e]-6,ey[e]-8,12,16))
                    {
                        health-=5;
                        eggAlive[e]=false;
                    }
                    if(ey[e]>H) 
                    eggAlive[e]=false;
                }
            // hens
            if(state==PLAYING)
            {
                for(int i=0;i<MAX_HENS;i++)
                    if(henAlive[i])
                    {
                        hy[i]+=hspd[i]*dt;
                        if(rand()%1200==0) dropEgg(hx[i],hy[i]);
                        // bullet hit hen
                        for(int b=0;b<MAX_BULLETS;b++)
                            if(bulletAlive[b] &&
                               hit(bx[b]-2,by[b],4,14,hx[i]-20,hy[i]-30,40,48))
                            {
                                bulletAlive[b]=false;
                                henAlive[i]=false;
                                hensLeft--;
                                score+=10;
                            }
                            if(hit(px-25,py,50,22, hx[i]-20,hy[i]-30,40,48))
                            {
                                health -= 5;
                                henAlive[i] = false;
                                hensLeft--;
                            }   
                        // hen missed
                        if(hy[i]>H)
                        {
                            health-=5;
                            hy[i]=-(rand()%300);
                        }
                    }

                if(hensLeft<=0){
                    spawnBoss();
                    state=BOSS_FIGHT;
                }
            }

            // boss
            if(state==BOSS_FIGHT && bossAlive){
                bossX+=bossVX*dt;
                if(bossX<80||bossX>W-80) bossVX=-bossVX;

                if(rand()%30==0) dropEgg(bossX-80,bossY+40);
                if(rand()%30==0) dropEgg(bossX+80,bossY+40);

                for(int b=0;b<MAX_BULLETS;b++)
                    if(bulletAlive[b] &&
                       hit(bx[b]-2,by[b],4,14,bossX-90,bossY-70,180,150)){
                        bulletAlive[b]=false;
                        bossHP--;
                        score+=20;
                    }

                if(bossHP<=0){
                    bossAlive=false;
                    state=LEVEL_COMPLETE;
                }
            }

            if(health<=0) 
            state=GAME_OVER;
        }

        // ===== LEVEL COMPLETE (ENTER / ESC) =====
        if(state==LEVEL_COMPLETE){
            center.setString(
                "LEVEL COMPLETE\n"
                "Score: " + to_string(score) + "\n"
                "Press ENTER to Continue\n"
                "Press ESC to Exit"
);
            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter)){
                level++;
                health=100;
                px=W/2; py=H-70;
                resetBullets();
                resetEggs();
                bossAlive=false;
                spawnLevel(level);
                state=PLAYING;
            }
            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape)){
                window.close(); 
            }
        }

        // ===== GAME OVER (ENTER / ESC) =====
        if(state==GAME_OVER)
        {
            center.setString("GAME OVER\nPress ENTER to Try Again\nPress ESC to Exit");
            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter)){
                health=100;
                px=W/2; py=H-70;
                resetBullets();
                resetEggs();
                bossAlive=false;
                spawnLevel(level); // SAME LEVEL
                state=PLAYING;
            }
            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape)){
                window.close(); // ✅ ESC exits game
            }
        }
        // ===== DRAW =====
        window.clear(sf::Color(5,0,25));
        for(int i=0;i<MAX_HENS;i++)
            if(henAlive[i]) drawHen(window,hx[i],hy[i],1.f,sf::Color::Cyan);
        if(bossAlive)
        {
            drawHen(window,bossX,bossY,3.f,sf::Color(120,120,255));

            sf::RectangleShape bgBar({240,16});
            bgBar.setPosition({W-260,10});
            bgBar.setFillColor(sf::Color(70,70,70));
            window.draw(bgBar);

            float r=(float)bossHP/BOSS_MAX_HP;
            sf::RectangleShape hpBar({240*r,16});
            hpBar.setPosition({W-260,10});
            hpBar.setFillColor(sf::Color::Red);
            window.draw(hpBar);
        }

        for(int e=0;e<MAX_EGGS;e++)
            if(eggAlive[e])
            {
                sf::CircleShape egg(6);
                egg.setScale({1,1.5});
                egg.setFillColor(sf::Color::White);
                egg.setPosition({ex[e]-6,ey[e]-8});
                window.draw(egg);
            }

        for(int b=0;b<MAX_BULLETS;b++)
            if(bulletAlive[b])
            {
                sf::RectangleShape f({3,14});
                f.setFillColor(sf::Color(255,220,120));
                f.setPosition({bx[b]-1.5f,by[b]});
                window.draw(f);
            }
        sf::RectangleShape player({50,22});
        player.setFillColor(sf::Color(100,255,160));
        player.setPosition({px-25,py});
        window.draw(player);
        hud.setString("Score: "+to_string(score)+"  Health: "+to_string(health)+"  Level: "+to_string(level));
        window.draw(hud);
        if(state==PAUSED)
        {
            center.setString("PAUSED\nPress R to Resume");
            window.draw(center);
        }
        if(state==LEVEL_COMPLETE || state==GAME_OVER)
        {
            window.draw(center);
        }
        window.display();
    }
    return 0;
}