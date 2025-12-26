#include<iostream>
#include<unistd.h>
#include<ctime>
#include<stdlib.h>
#include<vector>
#include<cstdlib>
#include<csignal>

using namespace std;

const int width = 80;
const int height = 40;
const int leftMargin = 30;		// frame will start from 30.
const int topMargin = 1;		// frame will start from 1.

struct Light {
    int x, y;          // current position
    int row;           // tree row (for recompute)
    int offset;        // position inside row
    int color;
    bool on;
};

struct Snow {
    int x, y;
    int speed;     // frames per movement
    int tick;
};



class Frame{
	public:
		int w, h;
		int x, y;

		Frame(int w, int h, int x, int y){
			this->w = w;
			this->h = h;
			this->x = x;
			this->y = y;
		}

		void createFrame(){
			int cy = y;
			printf("\033[%d;%dH", cy,x);
			for(int i = 0; i < w; i++){
				printf("_");
				fflush(stdout);
			}
			for(int i = 0; i < h-2; i++){
				cy++;
				printf("\033[%d;%dH", cy, x);
				printf("|");
				for(int j = 0; j < w-2; j++)
					printf(" ");
				printf("|");
			}
			cy++;
			printf("\033[%d;%dH", cy, x);
			for(int i = 0; i < w; i++)
				printf("-");
			cout << endl;
		}
};


class Tree{
	public:
		int treeH, treeW;
		int treex, treey;
		int trunkH, trunkW;
		int trunkx, trunky;

		Tree(int treeH, int trunkH, int trunkW){
			this->treeH = treeH;
			this->treeW = 2*treeH-1;
			this->trunkW = trunkW;
			this->trunkH = trunkH;

			this->treex = leftMargin+(width)/2;					// max_x value from where tree will start
			this->treey = topMargin-1+height-treeH-trunkH;		// y value from where tree will start
	
			this->trunkx = treex-trunkW/2;						// x value from where trunk will start.
			this->trunky = topMargin-1+height-trunkH;			// y value from where trunk will start.
		}

		void createTree(){
			int cx = treex, cy = treey;

			// for leaves part
			for(int i = 0; i < treeH; i++){
				printf("\033[%d;%dH", cy, cx);	
				for(int j = 0; j < 2*i+1; j++){
					cout << "*";
				}
				cx--;
				cy++;
			}

			// for trunk part
			
			cx = trunkx, cy = trunky;
			for(int i = 0; i < trunkH; i++){
				printf("\033[%d;%dH", cy, cx);
				for(int j = 0; j < trunkW; j++){
					printf("#");
				}
				cy++;
			}

			
		}
};

void drawLights(const vector<Light>& L) {
    for (auto& l : L) {
        if (l.on) {
            printf("\033[%d;%dH\033[%dm*\033[0m", l.y, l.x, l.color);
        }
    }
}


void generateLights(const Tree& t, int mid, vector<Light>& L) {

    for (int row = 2; row < t.treeH; row += 2) {

        int rowWidth = 2 * row + 1;
        int startX = mid - rowWidth / 2;

        int count = rand() % 2 + 1;   // 1–2 lights per row

        for (int i = 0; i < count; i++) {
            Light l;
            l.row = row;
            l.offset = 1 + rand() % (rowWidth - 2);

            l.x = startX + l.offset;
            l.y = t.treey + row;

            l.color = 41 + rand() % 6;
            l.on = true;

            L.push_back(l);
        }
    }
}

void blinkPattern(vector<Light>& L) {
    for (auto& l : L) {
        if (rand() % 6 == 0) {     // blink chance
            l.on = !l.on;
        }
        if (rand() % 10 == 0) {
            l.color = 41 + rand() % 6;
        }
    }
}

void diagonalPattern(vector<Light>& L, int mid) {
    for (auto& l : L) {
        l.offset += 1;
        int rowWidth = 2 * l.row + 1;

        if (l.offset >= rowWidth - 1)
            l.offset = 1;

        l.x = mid - rowWidth / 2 + l.offset;
    }
}

void verticalPattern(vector<Light>& L, const Tree& t) {
    for (auto& l : L) {
        l.row += 1;

        if (l.row >= t.treeH)
            l.row = 2;

        int rowWidth = 2 * l.row + 1;
        int startX = (l.x + l.offset) - rowWidth / 2;

        l.y = t.treey + l.row;
    }
}

void generateSnow(vector<Snow>& snow, const Frame& frame, int count) {
    for (int i = 0; i < count; i++) {
        Snow s;
        s.x = frame.x + 1 + rand() % (frame.w - 2);
        s.y = frame.y + rand() % frame.h;
        s.speed = 1 + rand() % 3;   // slow variation
        s.tick = rand() % s.speed;
        snow.push_back(s);
    }
}

char backgroundAt(int x, int y, const Frame& f, const Tree& t, int mid) {

    // ── Frame borders ───────────────────
    if (y == f.y && x >= f.x && x < f.x + f.w) return '_';
    if (y == f.y + f.h - 1 && x >= f.x && x < f.x + f.w) return '-';
    if (x == f.x && y > f.y && y < f.y + f.h - 1) return '|';
    if (x == f.x + f.w - 1 && y > f.y && y < f.y + f.h - 1) return '|';

    // ── Tree leaves ─────────────────────
    for (int i = 0; i < t.treeH; i++) {

        int ty = t.treey + i;
        if (y != ty) continue;

        int rowWidth = 2 * i + 1;
        int startX = mid - rowWidth / 2;

        if (x >= startX && x < startX + rowWidth)
            return '*';
    }

    // ── Trunk ───────────────────────────
    if (y >= t.trunky && y < t.trunky + t.trunkH &&
        x >= t.trunkx && x < t.trunkx + t.trunkW)
        return '#';

    return ' ';
}


void updateSnow(vector<Snow>& snow, const Frame& frame, const Tree& tree, int mid) {

    for (auto& s : snow) {

        // restore background
        char bg = backgroundAt(s.x, s.y, frame, tree, mid);
        printf("\033[%d;%dH%c", s.y, s.x, bg);

        // move down
        s.y++;

        if (rand() % 3 == 0)
            s.x += (rand() % 2 ? 1 : -1);

        // wrap
        if (s.y >= frame.y + frame.h - 1) {
            s.y = frame.y + 1;
            s.x = frame.x + 1 + rand() % (frame.w - 2);
        }

        // clamp
        if (s.x <= frame.x) s.x = frame.x + 1;
        if (s.x >= frame.x + frame.w - 1) s.x = frame.x + frame.w - 2;

        // draw snow
        printf("\033[%d;%dH*", s.y, s.x);
    }
}



enum Pattern {
    BLINK,
    DIAGONAL,
};

void handleExit(int sig){
	printf("\033[%d;1H\033[?25h", height+2);
	exit(0); 
}



int main(){

	//handling before termination 
	signal(SIGINT,handleExit);

	// intial condition
	printf("\033[2J\033[1;1H\033[?25l");

	// seed for random
	srand(time(0));

	// Frame 
	Frame frame(width, height, leftMargin, topMargin);
	frame.createFrame();


	// Tree
	Tree tree(20, 7, 5);
	tree.createTree();

	// lights
	int mid = frame.x + frame.w / 2;
	vector<Light> lights;
	    generateLights(tree, mid, lights);
	
	    Pattern current = BLINK;
	    int frameCount = 0;

	    vector<Snow> snow;
	    generateSnow(snow, frame, 80);   // adjust count
	    
	
	    while (true) {
	
	        if (frameCount % 80 == 0) {
	            current = (Pattern)(rand() % 2);
	        }
	
	        switch (current) {
	            case BLINK:
	                blinkPattern(lights);
	                break;
	
	            case DIAGONAL:
	                diagonalPattern(lights, mid);
	                break;
	
	            // case VERTICAL:
	            //     verticalPattern(lights, tree);
	            //     break;
	        }
	
	        drawLights(lights);

	        updateSnow(snow, frame, tree, mid);
	
	        usleep(100000);
	        frameCount++;
	    }

	
	printf("\033[%d;%dH", height+2, 1);
	return 0;
}
