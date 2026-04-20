#include <iostream>
#include <vector>
#include <string>

using namespace std;

class player;

// base class
class game_object {
protected:
    char symbol;

public:
    game_object(char s) : symbol(s) {}
    virtual ~game_object() {}

    char get_symbol() { return symbol; }

    virtual bool is_passable() { return true; }
    virtual bool effect(player& p) = 0;
    virtual string inspect() { return "Object"; }
    virtual game_object* clone() = 0;
};

// player class
class player : public game_object {
private:
    int hp = 100;
    int str = 15;
    int def = 5;
    vector<string> keys;

public:
    int r, c;

    player() : game_object('@') {}

    int get_hp(){ return hp; }
    int get_str(){ return str; }
    int get_def(){ return def; }

    void add_hp(int v){ hp += v; }
    void add_str(int v){ str += v; }
    void add_def(int v){ def += v; }

    void add_key(string t){ keys.push_back(t); }

    bool has_key(string t){
        for(string k: keys) if(k==t) return true;
        return false;
    }

    void use_key(string t){
        for(int i=0;i<(int)keys.size();i++){
            if(keys[i]==t){ keys.erase(keys.begin()+i); return; }
        }
    }

    void print_stats(){
        cout << "HP: " << hp << " STR: " << str << " DEF: " << def << " Keys: ";
        if(keys.empty()) cout << "none";
        else for(string k: keys) cout << k << " ";
        cout << endl;
    }

    bool effect(player& p){ return false; }
    game_object* clone(){ return new player(); }
    string inspect(){
        string result = "Player - HP: "+to_string(hp)+" STR: "+to_string(str)+" DEF: "+to_string(def)+" Keys: ";
        if(keys.empty()) result += "none";
        else for(int i=0;i<(int)keys.size();i++){
            if(i>0) result += ", ";
            result += keys[i];
        }
        return result;
    }
};

// tiles
class empty_tile : public game_object {
public:
    empty_tile() : game_object('.') {}
    bool effect(player& p){ return false; }
    string inspect(){ return "Empty space."; }
    game_object* clone(){ return new empty_tile(); }
};

class wall : public game_object {
public:
    wall() : game_object('#') {}
    bool is_passable(){ return false; }
    bool effect(player& p){ cout << "Wall blocks you.\n"; return false; }
    string inspect(){ return "Wall - impassable."; }
    game_object* clone(){ return new wall(); }
};

class goal : public game_object {
public:
    goal() : game_object('X') {}
    bool effect(player& p){
        cout << "You reached the goal! Victory!\n";
        return false;
    }
    string inspect(){ return "Goal - reach this to win!"; }
    game_object* clone(){ return new goal(); }
};

class enemy : public game_object {
private:
    int hp, str, def;
public:
    enemy(int h=30, int s=8, int d=3) : game_object('E'){ hp=h; str=s; def=d; }

    bool effect(player& p){
        cout << "An enemy appears! (HP:" << hp << " STR:" << str << " DEF:" << def << ")\n";
        int round = 1;
        while(p.get_hp()>0 && hp>0){
            cout << "--- Round " << round++ << " ---\n";
            int dmg = p.get_str()-def;
            if(dmg<0) dmg=0;
            hp-=dmg;
            cout << "  You deal " << dmg << " damage. Enemy HP: " << (hp<0?0:hp) << "\n";

            if(hp<=0){ cout << "Enemy defeated!\n"; return true; }

            dmg = str-p.get_def();
            if(dmg<0) dmg=0;
            p.add_hp(-dmg);
            cout << "  Enemy deals " << dmg << " damage. Your HP: " << p.get_hp() << "\n";
        }
        if(p.get_hp()<=0) cout << "You were defeated!\n";
        return false;
    }

    string inspect(){ return "Enemy - HP: "+to_string(hp)+", STR: "+to_string(str)+", DEF: "+to_string(def); }
    game_object* clone(){ return new enemy(hp,str,def); }
};

// key and door
class key_item : public game_object {
    string color;
public:
    key_item(string c) : game_object('K'){ color=c; }
    bool effect(player& p){ cout << "Got " << color << " key!\n"; p.add_key(color); return true; }
    string inspect(){ return "Key - Color: "+color+". Opens matching "+color+" door."; }
    game_object* clone(){ return new key_item(color); }
};

class door : public game_object {
    string color;
public:
    door(string c) : game_object('D'){ color=c; }

    bool is_passable(){ return false; }

    bool effect(player& p){
        if(p.has_key(color)){
            cout << "Unlocked " << color << " door!\n";
            p.use_key(color);
            return true;
        }
        cout << "Need a " << color << " key!\n";
        return false;
    }

    string inspect(){ return "Locked Door - Color: "+color+". Requires "+color+" key."; }
    game_object* clone(){ return new door(color); }
};

// potions
class health_potion : public game_object {
    int amount;
public:
    health_potion(int a=20) : game_object('H'){ amount=a; }
    bool effect(player& p){ cout << "You drink a health potion. +" << amount << " HP.\n"; p.add_hp(amount); return true; }
    string inspect(){ return "Health Potion - restores "+to_string(amount)+" HP."; }
    game_object* clone(){ return new health_potion(amount); }
};

class strength_potion : public game_object {
    int amount;
public:
    strength_potion(int a=5) : game_object('S'){ amount=a; }
    bool effect(player& p){ cout << "You drink a strength potion. +" << amount << " STR.\n"; p.add_str(amount); return true; }
    string inspect(){ return "Strength Potion - adds "+to_string(amount)+" STR."; }
    game_object* clone(){ return new strength_potion(amount); }
};

class defense_potion : public game_object {
    int amount;
public:
    defense_potion(int a=3) : game_object('F'){ amount=a; }
    bool effect(player& p){ cout << "You drink a defense potion. +" << amount << " DEF.\n"; p.add_def(amount); return true; }
    string inspect(){ return "Defense Potion - adds "+to_string(amount)+" DEF."; }
    game_object* clone(){ return new defense_potion(amount); }
};

// damaging floors
class damaging_floor : public game_object {
protected:
    int dmg;
    string type_name;
public:
    damaging_floor(char s, string tn, int d) : game_object(s){ type_name=tn; dmg=d; }
    bool effect(player& p){
        dmg = get_shared_dmg(); // always read current shared value
        cout << "You step on " << type_name << "! You take " << dmg << " damage.\n";
        p.add_hp(-dmg);
        return false;
    }
    string inspect(){ dmg = get_shared_dmg(); return type_name+" Floor - deals "+to_string(dmg)+" damage each time you step on it."; }
    virtual int get_shared_dmg(){ return dmg; } // overridden by subclasses
};

class poison_floor : public damaging_floor {
public:
    static int shared_dmg;
    poison_floor(int d=-1) : damaging_floor('P',"Poison",shared_dmg){ if(d!=-1){ shared_dmg=d; dmg=d; } }
    int get_shared_dmg(){ return shared_dmg; }
    game_object* clone(){ return new poison_floor(); }
};
int poison_floor::shared_dmg = 5;

class lava_floor : public damaging_floor {
public:
    static int shared_dmg;
    lava_floor(int d=-1) : damaging_floor('V',"Lava",shared_dmg){ if(d!=-1){ shared_dmg=d; dmg=d; } }
    int get_shared_dmg(){ return shared_dmg; }
    game_object* clone(){ return new lava_floor(); }
};
int lava_floor::shared_dmg = 15;

class spike_floor : public damaging_floor {
public:
    static int shared_dmg;
    spike_floor(int d=-1) : damaging_floor('Z',"Spikes",shared_dmg){ if(d!=-1){ shared_dmg=d; dmg=d; } }
    int get_shared_dmg(){ return shared_dmg; }
    game_object* clone(){ return new spike_floor(); }
};
int spike_floor::shared_dmg = 8;

// dungeon class
class dungeon {
public:
    int rows, cols;
    string name;
    vector<vector<game_object*>> grid;

public:
    dungeon(int r, int c, string n){
        rows=r; cols=c; name=n;
        grid.resize(r, vector<game_object*>(c));
        for(int i=0;i<r;i++)
            for(int j=0;j<c;j++)
                grid[i][j]=new empty_tile();
    }

    ~dungeon(){
        for(auto& row:grid)
            for(auto o:row)
                delete o;
    }

    int get_rows(){ return rows; }
    int get_cols(){ return cols; }
    string get_name(){ return name; }
    void set_name(string n){ name=n; }
    game_object* get_cell(int r, int c){ return grid[r][c]; }

    void set(int r, int c, game_object* o){
        delete grid[r][c];
        grid[r][c]=o;
    }

    void deep_copy_into(dungeon& dest){ // copies all cells using virtual clone()
        for(int i=0;i<rows;i++)
            for(int j=0;j<cols;j++)
                dest.set(i,j,grid[i][j]->clone());
    }

    bool find_goal(){
        for(int i=0;i<rows;i++)
            for(int j=0;j<cols;j++)
                if(grid[i][j]->get_symbol()=='X') return true;
        return false;
    }

    bool find_player(int& pr, int& pc){
        for(int i=0;i<rows;i++)
            for(int j=0;j<cols;j++)
                if(grid[i][j]->get_symbol()=='@'){ pr=i; pc=j; return true; }
        return false;
    }

    void print(int pr, int pc){
        cout << "\n";
        // header row - pad to match row number width
        int row_width = (rows >= 10) ? 3 : 2;
        for(int i=0;i<row_width;i++) cout << " ";
        for(int j=0;j<cols;j++){
            if(cols>=10 && j+1<10) cout << " ";
            cout << j+1 << " ";
        }
        cout << endl;
        for(int i=0;i<rows;i++){
            // pad row numbers so they line up
            if(rows>=10 && i+1<10) cout << " ";
            cout << i+1 << " ";
            for(int j=0;j<cols;j++){
                if(cols>=10) cout << " "; // extra space for double-digit cols
                if(i==pr&&j==pc) cout << "@ ";
                else cout << grid[i][j]->get_symbol() << " ";
            }
            cout << endl;
        }
    }

    void print_legend(){
        cout << "\nLegend:\n";
        cout << "  @  You    #  Wall    X  Goal\n";
        cout << "  E  Enemy  K  Key     D  Door\n";
        cout << "  H  Health S  Str     F  Defense\n";
        cout << "  P  Poison V  Lava    Z  Spikes\n";
        cout << "  .  Empty\n\n";
    }
};

// input helpers
string to_lower(string s){ for(char& c:s) c=tolower(c); return s; }

int get_int(string prompt, int lo, int hi){
    while(true){
        cout << prompt;
        string s; cin >> s;
        try{
            int v=stoi(s);
            if(v>=lo && v<=hi) return v;
        } catch(...){}
        cout << "Enter a number between " << lo << " and " << hi << ".\n";
    }
}

int match_choice(string input, vector<string> options){
    try{
        int v=stoi(input);
        if(v>=1 && v<=(int)options.size()) return v-1;
    } catch(...){}
    string low=to_lower(input);
    for(int i=0;i<(int)options.size();i++)
        if(to_lower(options[i]).find(low)!=string::npos) return i;
    return -1;
}

int get_choice(string prompt, vector<string> options){ // loops until valid, mirrors get_int
    while(true){
        cout << prompt;
        string s; cin>>s;
        int v=match_choice(s,options);
        if(v!=-1) return v;
        cout << "Invalid choice. Try again.\n";
    }
}

// play a dungeon
void play(dungeon& original){
    dungeon d(original.get_rows(), original.get_cols(), original.get_name()); // working copy using virtual clone()
    original.deep_copy_into(d);

    player p;
    int pr, pc;
    if(!original.find_player(pr,pc)){ cout << "No player start found!\n"; return; }
    d.set(pr,pc,new empty_tile());
    p.r=pr; p.c=pc;

    d.print_legend();

    bool victory=false;

    while(p.get_hp()>0 && !victory){
        d.print(p.r,p.c);
        p.print_stats();
        cout << "Move (WASD, Inspect, Quit): ";
        string m; cin>>m;
        m=to_lower(m);

        if(m=="quit"){ cout << "You retreat from the dungeon.\n"; return; }

        if(m=="inspect"){
            int r=get_int("Row: ",1,d.get_rows())-1;
            int c=get_int("Col: ",1,d.get_cols())-1;
            if(r==p.r && c==p.c)
                cout << p.inspect() << "\n";
            else
                cout << d.get_cell(r,c)->inspect() << "\n";
            continue;
        }

        int nr=p.r, nc=p.c;
        if(m=="w") nr--;
        else if(m=="s") nr++;
        else if(m=="a") nc--;
        else if(m=="d") nc++;
        else{ cout << "Invalid input.\n"; continue; }

        if(nr<0||nr>=d.get_rows()||nc<0||nc>=d.get_cols()){ cout << "Out of bounds!\n"; continue; }

        game_object* obj=d.get_cell(nr,nc);
        char sym=obj->get_symbol();

        if(!obj->is_passable()){
            bool removed=obj->effect(p);
            if(!removed) continue;         // still blocked
            d.set(nr,nc,new empty_tile()); // door unlocked
        } else {
            bool removed=obj->effect(p);
            if(p.get_hp()<=0){ cout << "Game Over!\n"; return; }
            if(sym=='X'){ victory=true; break; }
            if(removed) d.set(nr,nc,new empty_tile());
        }

        int old_r=p.r, old_c=p.c;
        p.r=nr; p.c=nc;
        // only clear old position if it wasn't a damaging floor (those persist)
        char old_sym=d.get_cell(old_r,old_c)->get_symbol();
        bool is_floor=(old_sym=='P'||old_sym=='V'||old_sym=='Z');
        if(!is_floor) d.set(old_r,old_c,new empty_tile());
    }

    if(!victory && p.get_hp()<=0) cout << "Game Over!\n";
}

// dungeon editor
void editor(vector<dungeon*>& ds, int edit_index=-1){
    int r, c;
    string name;

    if(edit_index>=0){
        cout << "Editing: " << ds[edit_index]->get_name() << "\n";
        r=ds[edit_index]->get_rows();
        c=ds[edit_index]->get_cols();
        name=ds[edit_index]->get_name();
    } else {
        r=get_int("Rows: ",2,50);
        c=get_int("Cols: ",2,50);
        cout << "Name: "; cin >> name;
    }

    dungeon* d=new dungeon(r,c,name);
    if(edit_index>=0) ds[edit_index]->deep_copy_into(*d);

    bool has_player=false;
    int pr,pc;
    if(d->find_player(pr,pc)) has_player=true;

    while(true){
        d->print(-1,-1);
        cout << "1) Wall       (#)\n";
        cout << "2) Player     (@)\n";
        cout << "3) Goal       (X)\n";
        cout << "4) Enemy      (E)\n";
        cout << "5) Key        (K)\n";
        cout << "6) Door       (D)\n";
        cout << "7) Potion     (H/S/F)\n";
        cout << "8) Floor      (P/V/Z)\n";
        cout << "9) Empty      (.)\n";
        cout << "Inspect / Quit\n";

        string s; cin>>s;
        s=to_lower(s);

        if(s=="quit"){
            int pr,pc;
            if(!d->find_player(pr,pc)){ cout << "Dungeon needs a player (@) before saving!\n"; continue; }
            if(!d->find_goal()){ cout << "Dungeon needs a goal (X) before saving!\n"; continue; }
            break;
        }

        if(s=="inspect"){
            int row=get_int("Row: ",1,r)-1;
            int col=get_int("Col: ",1,c)-1;
            cout << d->get_cell(row,col)->inspect() << "\n";
            continue;
        }

        // map number or full word only (no single letter shortcuts)
        string cat="";
        if(s=="1"||s=="wall")          cat="wall";
        else if(s=="2"||s=="player")   cat="player";
        else if(s=="3"||s=="goal")     cat="goal";
        else if(s=="4"||s=="enemy")    cat="enemy";
        else if(s=="5"||s=="key")      cat="key";
        else if(s=="6"||s=="door")     cat="door";
        else if(s=="7"||s=="potion")   cat="potion";
        else if(s=="8"||s=="floor")    cat="floor";
        else if(s=="9"||s=="empty")    cat="empty";
        else{ cout << "Invalid object.\n"; continue; }

        int row=get_int("Row: ",1,r)-1;
        int col=get_int("Col: ",1,c)-1;

        if(d->get_cell(row,col)->get_symbol()=='@') has_player=false;

        game_object* obj=nullptr;

        if(cat=="empty"){ d->set(row,col,new empty_tile()); continue; }
        else if(cat=="wall")   obj=new wall();
        else if(cat=="player"){
            // remove existing player first if there is one
            if(has_player){
                for(int i=0;i<r;i++)
                    for(int j=0;j<c;j++)
                        if(d->get_cell(i,j)->get_symbol()=='@')
                            d->set(i,j,new empty_tile());
            }
            obj=new player(); has_player=true;
        }
        else if(cat=="goal")   obj=new goal();
        else if(cat=="enemy"){
            int hp=get_int("Enemy HP: ",1,999);
            int str=get_int("Enemy STR: ",1,99);
            int def=get_int("Enemy DEF: ",0,99);
            obj=new enemy(hp,str,def);
        }
        else if(cat=="key"){
            vector<string> colors={"Red","Blue","Green","Gold","Silver"};
            for(int i=0;i<(int)colors.size();i++) cout<<i+1<<") "<<colors[i]<<"\n";
            int ci=get_choice("Key color: ",colors);
            obj=new key_item(to_lower(colors[ci]));
        }
        else if(cat=="door"){
            vector<string> colors={"Red","Blue","Green","Gold","Silver"};
            for(int i=0;i<(int)colors.size();i++) cout<<i+1<<") "<<colors[i]<<"\n";
            int ci=get_choice("Door color: ",colors);
            obj=new door(to_lower(colors[ci]));
        }
        else if(cat=="potion"){
            vector<string> ptypes={"Health","Strength","Defense"};
            for(int i=0;i<(int)ptypes.size();i++) cout<<i+1<<") "<<ptypes[i]<<"\n";
            int pi=get_choice("Potion type: ",ptypes);
            if(pi==0){ int a=get_int("HP amount: ",1,999); obj=new health_potion(a); }
            else if(pi==1){ int a=get_int("STR amount: ",1,99); obj=new strength_potion(a); }
            else{ int a=get_int("DEF amount: ",1,99); obj=new defense_potion(a); }
        }
        else if(cat=="floor"){
            vector<string> ftypes={"Poison","Lava","Spikes"};
            for(int i=0;i<(int)ftypes.size();i++) cout<<i+1<<") "<<ftypes[i]<<"\n";
            int fi=get_choice("Floor type: ",ftypes);
            int dmg=get_int("Damage per step: ",1,999);
            if(fi==0) obj=new poison_floor(dmg);
            else if(fi==1) obj=new lava_floor(dmg);
            else obj=new spike_floor(dmg);
        }

        if(obj) d->set(row,col,obj);
    }

    int dupe=-1; // check for a dungeon with the same name
    for(int i=0;i<(int)ds.size();i++){
        if(i!=edit_index && ds[i]->get_name()==d->get_name()){ dupe=i; break; }
    }

    if(dupe>=0){
        cout << "Dungeon \"" << d->get_name() << "\" already exists. Overwrite? (Y/N): ";
        string yn; cin>>yn;
        if(to_lower(yn)=="y"||to_lower(yn)=="yes"){
            delete ds[dupe];
            ds[dupe]=d;
            cout << "Updated.\n";
        } else { cout << "Not saved.\n"; delete d; }
    } else if(edit_index>=0){
        delete ds[edit_index];
        ds[edit_index]=d;
        cout << "Saved.\n";
    } else {
        ds.push_back(d);
        cout << "Dungeon \"" << d->get_name() << "\" saved!\n";
    }
}

// preset dungeons
dungeon* d1(){
    dungeon* d=new dungeon(5,5,"Tutorial");
    d->set(0,0,new player());
    d->set(0,4,new goal());
    d->set(1,2,new health_potion(20));
    d->set(2,0,new key_item("red"));
    d->set(2,4,new enemy(30,8,3));
    d->set(3,1,new door("red"));
    d->set(3,4,new strength_potion(5));
    d->set(4,0,new wall());
    d->set(4,1,new wall());
    return d;
}

dungeon* d2(){
    dungeon* d=new dungeon(5,6,"Castle");
    d->set(0,0,new player());
    d->set(0,5,new goal());
    d->set(1,0,new wall());
    d->set(1,1,new wall());
    d->set(1,2,new wall());
    d->set(2,1,new enemy(40,10,4));
    d->set(2,3,new key_item("blue"));
    d->set(3,3,new door("blue"));
    d->set(3,4,new lava_floor());
    d->set(4,2,new defense_potion(3));
    return d;
}

// main
int main(){
    cout << "Welcome to Magic Tower: Revenge of the Warlock Part VII\n";

    vector<dungeon*> ds;
    ds.push_back(d1());
    ds.push_back(d2());

    vector<string> main_options={"Play","Editor","Edit existing","Exit"};

    while(true){
        cout << "\n";
        for(int i=0;i<(int)main_options.size();i++)
            cout << i+1 << ") " << main_options[i] << "\n";
        int choice=get_choice("Choice: ",main_options);

        if(choice==0){
            if(ds.empty()){ cout << "No dungeons!\n"; continue; }
            vector<string> names;
            for(int i=0;i<(int)ds.size();i++){ cout<<i+1<<") "<<ds[i]->name<<"\n"; names.push_back(ds[i]->name); }
            int idx=get_choice("Choice: ",names);
            play(*ds[idx]);
        }
        else if(choice==1){ editor(ds); }
        else if(choice==2){
            if(ds.empty()){ cout << "No dungeons to edit!\n"; continue; }
            vector<string> names;
            for(int i=0;i<(int)ds.size();i++){ cout<<i+1<<") "<<ds[i]->name<<"\n"; names.push_back(ds[i]->name); }
            int idx=get_choice("Choice: ",names);
            editor(ds,idx);
        }
        else{ cout << "Goodbye!\n"; break; }
    }

    for(auto d:ds) delete d;
}

