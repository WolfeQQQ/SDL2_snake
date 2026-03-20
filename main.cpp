
#define _USE_MATH_DEFINES
#include<math.h>
#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include<time.h>

extern "C" {
#include"./SDL2-2.0.10/include/SDL.h"
#include"./SDL2-2.0.10/include/SDL_main.h"
}

#define SCREEN_WIDTH	800	//Szerokosc ekranu
#define SCREEN_HEIGHT	600 //Wysokosc ekranu
#define BOARD_SIZE 16	//Rozmiar planszy (kwadrat)
#define BOARD_DIMENSION 400 //Szerokosc planszy na ekranie
#define SPEED_UP 8 //Czas po ktorym gra przyspiesza
#define SPEED_UP_VALUE 0.9 //Mnoznik przyspieszenia
#define SPEED_DOWN_VALUE 1.1 //Mnoznik spowolnienia
#define POINTS_FOR_BLUE_DOT 100 
#define RED_DOT_TIME 5 //Czas na ile pojawia sie czerwona kropka
#define POINTS_FOR_RED_DOT 500 
#define RED_DOT_SEGMENTS 1 //ile segmentow węża zniknie po zjedzeniu czerwonej kropki
#define NUM_OF_BEST_SCORES 3 //ilosc najlepszych wynikow
#define MAX_NAME_LENGTH 5	//maksymalna dlugosc nicku

typedef struct Snake {
	int x;
	int y; 
	int dir; //0 - góra, 1 - dół, 2 - lewo, 3 - prawo
	Snake *next;
}; //struktura snake'a

typedef struct {
	int x;
	int y;
}BlueDot; //struktura niebieskiej kropki

typedef struct { 
	int x;
	int y;
	int effect; //0 - zmniejszenie długości weza, 1 - spowolnienie weza
	int time; //po ilu pojawi sie kropka 5-15s
}RedDot; //struktura czerwonej kropki

typedef struct {
	int score;
	char name[MAX_NAME_LENGTH];
}BestScores; // struktura najlepszych wynikow

void InitSnake(Snake **head, Snake **tail) { //wczytanie i alokacja pamieci dla snake'a
    *head = (Snake*)malloc(sizeof(Snake));
    if (*head == NULL) {
        fprintf(stderr, "Błąd alokacji pamięci dla segmentu węża!\n");
        return;
    }
    (*head)->x = rand() % BOARD_SIZE;
    (*head)->y = rand() % BOARD_SIZE;
    (*head)->dir = 0;
    (*head)->next = NULL;	//losowanie pozycji snake'a

    *tail = (Snake*)malloc(sizeof(Snake));
    if (*tail == NULL) {
        fprintf(stderr, "Błąd alokacji pamięci dla segmentu węża!\n");
        free(*head);
        *head = NULL;
        return;
    }

    (*tail)->x = (*head)->x;
    (*tail)->y = (*head)->y - 1; 
    (*tail)->dir = (*head)->dir;
    (*tail)->next = NULL;	//ustawienie drugiego segmentu za glowa

    (*head)->next = *tail; 
}

void FreeSnake(Snake *head) {	//zwolnienie pamieci po grze
    Snake *current = head;
    while (current != NULL) {
        Snake *next = current->next;
        free(current);
        current = next;
    }
}

void AddSegment(Snake **tail) {	//alokacja pamieci i dodanie segmentu do snake'a
    Snake *nowy = (Snake*)malloc(sizeof(Snake));
    if (nowy == NULL) {
        fprintf(stderr, "Błąd alokacji pamięci dla segmentu węża!\n");
        return; 
    }
	switch ((*tail)->dir) {	//ustawienie nowego segmentu zaleznie od kierunku ogona
		case 0: 
			nowy->x = (*tail)->x; 
			nowy->y = (*tail)->y + 1; 
			break;
		case 1: 
			nowy->x = (*tail)->x; 
			nowy->y = (*tail)->y - 1;
			break;
		case 2: 
			nowy->x = (*tail)->x + 1; 
			nowy->y = (*tail)->y;
			break;
		case 3: 
			nowy->x = (*tail)->x - 1; 
			nowy->y = (*tail)->y; 
			break;
	}
    nowy->dir = (*tail)->dir;  //ustawienie kierunku nowego segmentu
    nowy->next = NULL;

    (*tail)->next = nowy; 
    *tail = nowy; //przesuniecie ogona na nowy segment
}

void DrawSnake(SDL_Renderer *renderer, int x, int y, Snake *head) { //rysowanie snake'a
    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255); 
    int snakeSize = BOARD_DIMENSION / BOARD_SIZE;

	SDL_Rect snakeHead;
	snakeHead.w = snakeSize;
	snakeHead.h = snakeSize;
	snakeHead.x = x + head->x * snakeSize;
	snakeHead.y = y + head->y * snakeSize;
	SDL_RenderFillRect(renderer, &snakeHead);
    Snake *current = head -> next;
    while (current != NULL) {
		SDL_Rect snakeBody;
		snakeBody.w = snakeSize *3/4;
		snakeBody.h = snakeSize *3/4;
        snakeBody.x = x + current->x * snakeSize + (snakeSize - snakeBody.w) / 2; 
        snakeBody.y = y + current->y * snakeSize + (snakeSize - snakeBody.h) / 2; 

        SDL_RenderFillRect(renderer, &snakeBody);
        current = current->next;
    }
}

void MoveSnake(Snake *head) { //przesuniecie snake'a
    
    int prevX = head->x;	//zapamietanie pozycji glowy
    int prevY = head->y;
    int prevDir = head->dir;

    switch (head->dir) {	//przesuniecie glowy
        case 0: head->y--; break;
        case 1: head->y++; break;
        case 2: head->x--; break;
        case 3: head->x++; break;
    }

    
    Snake *current = head->next;
    while (current != NULL) {	//przesuniecie reszty segmentow
        int tempX = current->x;
        int tempY = current->y;
        int tempDir = current->dir;

        current->x = prevX;
        current->y = prevY;
        current->dir = prevDir;

        prevX = tempX;
        prevY = tempY;
        prevDir = tempDir;

        current = current->next;
    }
}

void DeleteSegment(Snake **head, Snake **tail){ //usuniecie segmentu snake'a
	
	Snake *current = *head;
	Snake *prev = NULL;
	int dlugosc = 0;

	while (current -> next != NULL){
		dlugosc++;
		prev = current;
		current = current -> next;
	}
	if (dlugosc <= RED_DOT_SEGMENTS){
		return;
	}
	for (int i = 0; i < RED_DOT_SEGMENTS; i++){ 
		if (prev != NULL){
			free(current);
			prev -> next = NULL;
			*tail = prev; 
			current = prev;
			prev = NULL;

			if (current != *head){	
				prev = *head;
				while (prev -> next != current){
					prev = prev -> next;
				}
			}
		}
		
	}
}

void InitBlueDot(BlueDot *BlueDot){ //inicjalizacja niebieskiej kropki
	BlueDot->x = rand() % BOARD_SIZE; 
	BlueDot->y = rand() % BOARD_SIZE;
}

int CheckRedDotPosition(Snake *head, RedDot *redDot){ //sprawdzenie czy czerwona kropka nie pojawia sie na snake'u
	Snake *current = head;
	while (current != NULL){
		if (current->x == redDot->x && current->y == redDot->y){
			return 1;
		}
		else current = current->next;
	}
	return 0;
}

void InitRedDot(RedDot *RedDot, Snake *head){ //inicjalizacja czerwonej kropki
	RedDot->effect = rand() % 2;
	RedDot->time = rand() % 11 + RED_DOT_TIME;
	do {
		RedDot->x = rand() % BOARD_SIZE;
		RedDot->y = rand() % BOARD_SIZE;
	}
	while (CheckRedDotPosition(head, RedDot) == 1);	//sprawdzenie czy czerwona kropka nie pojawia sie na snake'u
}

void DrawRedDot(  SDL_Renderer *renderer, RedDot RedDot, int x, int y){ //rysowanie czerwonej kropki
	SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
	int squareSize = (BOARD_DIMENSION / BOARD_SIZE);
	SDL_Rect square;
	square.w = squareSize * 3/4;
	square.h = squareSize * 3/4;
	square.x = x + RedDot.x * squareSize + (squareSize - square.w) / 2;
	square.y = y + RedDot.y * squareSize + (squareSize - square.h) / 2;
	SDL_RenderFillRect(renderer, &square);
}

void DrawBlueDot(SDL_Renderer *renderer, BlueDot BlueDot, int x, int y){ //rysowanie niebieskiej kropki
	SDL_SetRenderDrawColor(renderer, 0, 0, 255, 255);
	int squareSize = (BOARD_DIMENSION / BOARD_SIZE);
	SDL_Rect square;
	square.w = squareSize * 3/4;
	square.h = squareSize * 3/4;
	square.x = x + BlueDot.x * squareSize + (squareSize - square.w) / 2;
	square.y = y + BlueDot.y * squareSize + (squareSize - square.h) / 2;
	SDL_RenderFillRect(renderer, &square);
}

int CheckBlueDotPosition(Snake *head, BlueDot *blueDot){	//sprawdzenie czy niebieska kropka nie pojawia sie na snake'u
	Snake *current = head;
	while (current != NULL){
		if (current->x == blueDot->x && current->y == blueDot->y){
			return 1;
		}
		else current = current->next;
	}
	return 0;
}

void CollisionWithBlueDot (Snake *head, BlueDot *blueDot,Snake **tail, int *points){	//kolizja z niebieska kropka
	if (head->x == blueDot->x && head->y == blueDot->y){
		AddSegment(tail);	//dodanie segmentu	
		do {
			blueDot->x = rand() % BOARD_SIZE;	//losowanie nowej pozycji niebieskiej kropki
			blueDot->y = rand() % BOARD_SIZE;
		}
		while (CheckBlueDotPosition(head, blueDot) == 1);	
		*points += POINTS_FOR_BLUE_DOT;	//dodanie punktow
	}
}

int CollisionWithRedDot (Snake *head, RedDot *redDot, int *points, double redDotTimer){	//kolizja z czerwona kropka
	if (head->x == redDot->x && head->y == redDot->y){
		if (redDot->effect == 0){
			return 1; //skrocenie snake'a
		}
		else if (redDot->effect == 1){
			return 2; //zwolnienie snake'a
		}
		*points += POINTS_FOR_RED_DOT; //dodanie punktow
		InitRedDot(redDot, head);	//inicjalizacja nowej czerwonej kropki
		redDotTimer = redDot -> time;	//reset czasu
	}
	return 0;
}

void ColissionWithWall(Snake *head){ //kolizja z sciana
	if (head->x < 0) { // lewa
		if (head-> y == 0 && head->dir == 2){	//gorny lewy rog
			head -> dir = 1;
			head -> x = 0;
			head -> y ++ ;
		}
		else if (head->dir ==2){ //reszta przypadkow
			head -> dir = 0;
			head -> x = 0;
			head -> y -- ;
		}
	}
	else if (head -> x == BOARD_SIZE) { //prawa
		if (head-> y == (BOARD_SIZE)-1 && head->dir == 3){	//dolny prawy rog
			head -> dir = 0;
			head -> x = (BOARD_SIZE)-1;
			head -> y -- ;
		}
		else if (head->dir ==3){ //reszta przypadkow
			head -> dir = 1;
			head -> x = (BOARD_SIZE)-1;
			head -> y ++ ;
		}
	}
	else if (head->y < 0) { //gora
		if (head -> x == (BOARD_SIZE) -1  && head->dir == 0){	//gorny prawy rog
			head -> dir = 2;
			head -> y = 0;
			head -> x --;
		}
		else if (head -> dir == 0){	//reszta przypadkow
			head -> dir = 3; 
			head -> y = 0;
			head -> x ++;
		}
	}
	else if ( head -> y == BOARD_SIZE) { //dol
		if ( head -> x == 0 && head->dir == 1){	//dolny lewy rog
			head -> dir = 3;
			head -> y = (BOARD_SIZE)-1;
			head -> x ++;
		}
		else if(head -> dir == 1){ //reszta przypadkow
			head -> dir = 2;
			head -> y = (BOARD_SIZE)-1;
			head -> x --;
		}
	}
}

int CollisionWithSnake(Snake *head){ //kolizja z samym soba
	Snake *current = head -> next;
	while (current != NULL){ //sprawdzenie kolizji dla kazdego segmentu
		if (head->x == current->x && head->y == current->y){
			return 1;
		}
		current = current->next;
	}
	return 0;
}

void DrawRedDotProgress(SDL_Renderer *renderer, double redDotTimer) {	//rysowanie paska czasu czerwonej kropki
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255); 
    SDL_Rect bar;
    bar.w = (int)(SCREEN_WIDTH *(redDotTimer / RED_DOT_TIME) - 1);	//obliczenie dlugosci paska 
    bar.h = 34;
    bar.x = 5;
    bar.y = SCREEN_HEIGHT - 39; 
    SDL_RenderFillRect(renderer, &bar);
}

void RedDotLogic(SDL_Renderer *renderer, RedDot *redDot, Snake *head, Snake **tail, 
						int *points, double *redDotTimer, int *redDotExist, int board_x, int board_y, double delta, double *move) {	//logika czerwonej kropki
							
		*redDotTimer -= delta;	//odliczanie czasu
	if (*redDotTimer <= 0 && *redDotExist == 0){	//pojawienie sie czerwonej kropki po uplywie czasu
			*redDotTimer = RED_DOT_TIME;
			*redDotExist = 1;
		}
		if (*redDotExist == 1){	//rysowanie i kolizja z czerwona kropka
			DrawRedDot(renderer, *redDot, board_x, board_y);
			DrawRedDotProgress(renderer, *redDotTimer);
			if (CollisionWithRedDot(head, redDot, points, *redDotTimer) == 1){	//zmniejszenie dlugosci snake'a
				InitRedDot(redDot, head);
				*redDotTimer = redDot -> time;
				*redDotExist = 0;
				*points += POINTS_FOR_RED_DOT;
				DeleteSegment(&head, tail);

			}
			else if (CollisionWithRedDot(head, redDot, points, *redDotTimer) == 2){ //zwolnienie snake'a
				InitRedDot(redDot, head);
				*redDotTimer = redDot -> time;
				*redDotExist = 0;
				*points += POINTS_FOR_RED_DOT;
				*move *= SPEED_DOWN_VALUE;
			}
			if (*redDotTimer <= 0){	//po uplywie czasu czerwona kropka znika
				InitRedDot(redDot, head);
				*redDotTimer = redDot -> time;
				*redDotExist = 0;
			}
		}
}

void ReadBestScores(BestScores bestScores[]){	//wczytanie najlepszych wynikow z pliku
	FILE *file;
	file = fopen("BestScores.txt", "r");
	if (file == NULL){
		fprintf(stderr, "Nie mozna otworzyc pliku BestScores.txt\n");
		return;
	}
	else {
		for (int i=0; i<NUM_OF_BEST_SCORES;i++){
			int wczytane = fscanf(file, "%s %d", bestScores[i].name, &bestScores[i].score);
			if (wczytane != 2){
				fprintf(stderr, "Blad odczytu z pliku BestScores.txt\n");
				return;
			}
		}
	}
	fclose(file);
}

void SaveBestScores(BestScores bestScores[]){	//zapis najlepszych wynikow do pliku
	FILE *file;
	file = fopen("BestScores.txt", "w");
	if (file == NULL){
		fprintf(stderr, "Nie mozna otworzyc pliku BestScores.txt\n");
		return;
	}
	else {
		for (int i=0; i<NUM_OF_BEST_SCORES;i++){
			fprintf(file, "%s %d\n", bestScores[i].name, bestScores[i].score);
		}
	}
	fclose(file);
}

// Z SZABLONU //
// Z SZABLONU //

// narysowanie napisu txt na powierzchni screen, zaczynając od punktu (x, y)
// charset to bitmapa 128x128 zawierająca znaki
void DrawString(SDL_Surface *screen, int x, int y, const char *text,
                SDL_Surface *charset) {
	int px, py, c;
	SDL_Rect s, d;
	s.w = 8;
	s.h = 8;
	d.w = 8;
	d.h = 8;
	while(*text) {
		c = *text & 255;
		px = (c % 16) * 8;
		py = (c / 16) * 8;
		s.x = px;
		s.y = py;
		d.x = x;
		d.y = y;
		SDL_BlitSurface(charset, &s, screen, &d);
		x += 8;
		text++;
		};
	};

// narysowanie na ekranie screen powierzchni sprite w punkcie (x, y)
// (x, y) to punkt środka obrazka sprite na ekranie
void DrawSurface(SDL_Surface *screen, SDL_Surface *sprite, int x, int y) {
	SDL_Rect dest;
	dest.x = x - sprite->w / 2;
	dest.y = y - sprite->h / 2;
	dest.w = sprite->w;
	dest.h = sprite->h;
	SDL_BlitSurface(sprite, NULL, screen, &dest);
	};

// rysowanie pojedynczego pixela
void DrawPixel(SDL_Surface *surface, int x, int y, Uint32 color) {
	int bpp = surface->format->BytesPerPixel;
	Uint8 *p = (Uint8 *)surface->pixels + y * surface->pitch + x * bpp;
	*(Uint32 *)p = color;
	};


// rysowanie linii o długości l w pionie (gdy dx = 0, dy = 1) 
// bądź poziomie (gdy dx = 1, dy = 0)
void DrawLine(SDL_Surface *screen, int x, int y, int l, int dx, int dy, Uint32 color) {
	for(int i = 0; i < l; i++) {
		DrawPixel(screen, x, y, color);
		x += dx;
		y += dy;
		};
	};

// rysowanie prostokąta o długości boków l i k
void DrawRectangle(SDL_Surface *screen, int x, int y, int l, int k,
                   Uint32 outlineColor, Uint32 fillColor) {
	int i;
	DrawLine(screen, x, y, k, 0, 1, outlineColor);
	DrawLine(screen, x + l - 1, y, k, 0, 1, outlineColor);
	DrawLine(screen, x, y, l, 1, 0, outlineColor);
	DrawLine(screen, x, y + k - 1, l, 1, 0, outlineColor);
	for(i = y + 1; i < y + k - 1; i++)
		DrawLine(screen, x + 1, i, l - 2, 1, 0, fillColor);
	};

// KONIEC SZABLONU//
// KONIEC SZABLONU// 

void DrawBoard(SDL_Renderer *renderer, int x, int y) //rysowanie planszy
{
	SDL_SetRenderDrawColor(renderer, 55, 55, 55, 255);
	int squareSize = BOARD_DIMENSION / BOARD_SIZE;
	SDL_Rect square;
	square.w = squareSize;
	square.h = squareSize;

	for (int i = 0; i < BOARD_SIZE; i++)
	{
		for (int j = 0; j < BOARD_SIZE; j++)
		{
			square.x = x + i * squareSize;	
			square.y = y + j * squareSize;
			SDL_RenderDrawRect(renderer, &square);
		}
	}
	return;
};

void InputNickname(SDL_Renderer *renderer, SDL_Surface *screen, SDL_Surface *charset, SDL_Texture *scrtex, char *nickname, int points){ //wprowadzenie nicku
	SDL_Event event;
	int quit = 0;
	int czarny = SDL_MapRGB(screen->format, 0x00, 0x00, 0x00);
    int zielony = SDL_MapRGB(screen->format, 0x00, 0xFF, 0x00);
    int czerwony = SDL_MapRGB(screen->format, 0xFF, 0x00, 0x00);
    int niebieski = SDL_MapRGB(screen->format, 0x11, 0x11, 0xCC);
	char text[128];

	while(!quit){
		SDL_FillRect(screen, NULL, czarny);	// wypisanie informacji 
		DrawRectangle(screen, (SCREEN_WIDTH/2) - 250, 20, 500, 54, zielony, niebieski);
		DrawRectangle(screen, (SCREEN_WIDTH/2) - 125 , (SCREEN_HEIGHT/2) - 84, 250, 36, zielony, niebieski);
		DrawRectangle(screen, (SCREEN_WIDTH/2) - 125 , (SCREEN_HEIGHT/2) - 36, 250, 36, zielony, niebieski);

		sprintf(text, "Gratulacje! Zdobyles %d punktow!", points);
		DrawString(screen, SCREEN_WIDTH / 2 - strlen(text) * 8 / 2, 35, text, charset);
		sprintf(text, "Zakwalifikowales sie do tabeli najlepszych wynikow!");
		DrawString(screen, SCREEN_WIDTH / 2 - strlen(text) * 8 / 2, 49, text, charset);

		sprintf(text, "Podaj swoj nick:");
		DrawString(screen, SCREEN_WIDTH / 2 - strlen(text) * 8 / 2, (SCREEN_HEIGHT/2)-70, text, charset);

		DrawString(screen, SCREEN_WIDTH / 2 - strlen(nickname) * 8 / 2, (SCREEN_HEIGHT/2)-24, nickname, charset);

		SDL_UpdateTexture(scrtex, NULL, screen->pixels, screen->pitch);
		SDL_RenderClear(renderer);
		SDL_RenderCopy(renderer, scrtex, NULL, NULL);

		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
		SDL_RenderPresent(renderer);

		while (SDL_PollEvent(&event)) {		// obsluga wpisania z klawiatury
			switch (event.type) {	
				case SDL_KEYDOWN:
					switch (event.key.keysym.sym) {
						case SDLK_RETURN:
							quit = 1;
							break;
						case SDLK_BACKSPACE:
							if (strlen(nickname) > 0) {
								nickname[strlen(nickname) - 1] = '\0';	//usuniecie ostatniego znaku
							}
							break;
						default:
							if (strlen(nickname) < MAX_NAME_LENGTH) {	
								char key = event.key.keysym.sym;
								if (key >= SDLK_a && key <= SDLK_z) {	//dodanie znaku do nicku
									nickname[strlen(nickname)] = key;
								}
							}
							break;
					}
					break;
				case SDL_QUIT:
					quit = 1;
					break;
			}
		}
	}
}

void UpdateBestScores(BestScores bestScores[], int points, SDL_Renderer *renderer, 
						SDL_Surface *screen, SDL_Surface *charset, SDL_Texture *scrtex){	//aktualizacja najlepszych wynikow
	for (int i = 0; i < NUM_OF_BEST_SCORES; i++){
		if (points > bestScores[i].score){	//sprawdzenie czy wynik jest lepszy niz w tabeli
			for (int j = NUM_OF_BEST_SCORES - 1; j > i; j--){	//przesuniecie wynikow w tabeli
				bestScores[j].score = bestScores[j-1].score;
				strcpy(bestScores[j].name, bestScores[j-1].name);		
			}
			bestScores[i].score = points;
			for (int j = 0; j < MAX_NAME_LENGTH; j++){	//wyczyszczenie poprzedniego nicku
				bestScores[i].name[j] = '\0';
			}
			InputNickname(renderer, screen, charset, scrtex, bestScores[i].name, points);
			
			break;
		}
	}
}

void DrawInfo(char text[], SDL_Surface *screen, SDL_Surface *charset, int czerwony, int niebieski, int zielony, int czarny, double worldTime, int points, double move){	//rysowanie informacji

	DrawRectangle(screen, 4, 4, SCREEN_WIDTH - 8, 72, zielony, niebieski);	

	sprintf(text, "Gierka w snake'a, czas trwania = %.1lf s, predkosc: %.2lf ", worldTime, move);
	DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, 10, text, charset); 

	sprintf(text, "Esc - wyjscie, N - nowa gra");
	DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, 26, text, charset);

	sprintf(text, "\030  Idz w gore, \031  Idz w dol, \032  Idz w lewo, \033  Idz w prawo" );
	DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, 42, text, charset);

	

	DrawRectangle(screen, 4, SCREEN_HEIGHT - 40, SCREEN_WIDTH - 8, 36, zielony, czarny);	//miejsce na pasek czasu czerwonej kropki
	DrawRectangle(screen, 4, SCREEN_HEIGHT - 80, SCREEN_WIDTH - 8, 36, zielony, niebieski);	

	sprintf(text, "Mozliwe efekty po zjedzeniu bonusu:");
	DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, SCREEN_HEIGHT - 74, text, charset);

	sprintf(text, "Zmniejszenie dlugosci weza || Spowolnienie weza");
	DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, SCREEN_HEIGHT - 58, text, charset);
}

void ResetGame(Snake **head, Snake **tail, BlueDot *blueDot, RedDot *redDot, int *points, double *move, 
				double *moveTime, double *speedUpTime, double *redDotTimer, int *redDotExist, double *worldTime, int *gameOver){ //resetowanie gry
    InitSnake(head, tail);
	InitBlueDot(blueDot);
	InitRedDot(redDot, *head);
	*redDotTimer = redDot -> time;
	*points = 0;
	*move = 0.2;
	*moveTime = 0;
	*speedUpTime = 0;
	*redDotExist = 0;
	*worldTime = 0;
	*gameOver = 0;  
}

int KeyPress(SDL_Event event, Snake *head){ //obsluga klawiszy w grze
	switch(event.type) {
				case SDL_KEYDOWN:
					switch (event.key.keysym.sym) {
						case SDLK_ESCAPE: 
							return 1;
							break;
						case SDLK_LEFT: 
							if (head->dir != 3) head->dir = 2;
							break;
						case SDLK_RIGHT:
							if (head->dir != 2) head->dir = 3;
							break;
						case SDLK_UP: 
							if (head->dir != 1) head->dir = 0;
							break;
						case SDLK_DOWN:
							if (head->dir != 0) head->dir = 1;
							break;
						case SDLK_n:
							return 2; 
							break;
					}
					break;
				case SDL_KEYUP:
					break;
				case SDL_QUIT:
					return 1;
					break;
				};
return 0;
}

void GameOver(SDL_Renderer *renderer, SDL_Surface *screen, SDL_Surface *charset, 
				SDL_Texture *scrtex, int *endGame, int points, BestScores bestScores[]){ //ekran przegranej
    SDL_Event event;
    int quit = 0;
    char text[128];
    int czarny = SDL_MapRGB(screen->format, 0x00, 0x00, 0x00);
    int zielony = SDL_MapRGB(screen->format, 0x00, 0xFF, 0x00);
    int czerwony = SDL_MapRGB(screen->format, 0xFF, 0x00, 0x00);
    int niebieski = SDL_MapRGB(screen->format, 0x11, 0x11, 0xCC);

    while (!quit) {
        SDL_FillRect(screen, NULL, czarny);
        DrawRectangle(screen, (SCREEN_WIDTH / 2) - 130, 20, 260, 36, zielony, niebieski); //rysowanie informacji oraz tabeli z najlepszymi wynikami
		DrawRectangle(screen, (SCREEN_WIDTH / 2) - 130, 60, 260, 36, zielony, niebieski);
		DrawRectangle(screen, (SCREEN_WIDTH / 2) - 130, 140, 260, 144, zielony, niebieski);

        DrawRectangle(screen, (SCREEN_WIDTH / 2) - 70, (SCREEN_HEIGHT / 2) + 28, 140, 36, czerwony, niebieski);
        DrawRectangle(screen, (SCREEN_WIDTH / 2) - 70, (SCREEN_HEIGHT / 2) + 68, 140, 36, czerwony, niebieski);

        sprintf(text, "GAME OVER");
        DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, 34, text, charset);
		
		sprintf(text, "Twoj wynik: %d", points);
		DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, 74, text, charset);

		sprintf(text, "Najlepsze wyniki:");
		DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, 154, text, charset);

		for (int i = 0; i < NUM_OF_BEST_SCORES; i++){ //wypisanie najlepszych wynikow
			sprintf(text, "%d. %s - %d", i+1, bestScores[i].name, bestScores[i].score);
			DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, 194 + i*20, text, charset);
		}

        sprintf(text, "Esc - wyjscie");
        DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, (SCREEN_HEIGHT / 2) + 42, text, charset);
        sprintf(text, "N - Nowa gra");
        DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, (SCREEN_HEIGHT / 2) + 82, text, charset);

        SDL_UpdateTexture(scrtex, NULL, screen->pixels, screen->pitch);
        SDL_RenderClear(renderer);
        SDL_RenderCopy(renderer, scrtex, NULL, NULL);

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderPresent(renderer);

        while (SDL_PollEvent(&event)) { //obsluga klawiatury
            if (event.type == SDL_KEYDOWN) {
                switch (event.key.keysym.sym) {
                case SDLK_n:	// Ponowne uruchomienie gry
                    return; 
                case SDLK_ESCAPE: // Wyjscie z gry
                    quit = 1;
					*endGame = 1;
                    break;
                }
            }
            else if (event.type == SDL_QUIT) {
                quit = 1;
				*endGame = 1;
            }
        }
    }
}

void game(SDL_Renderer *renderer, SDL_Surface *screen, SDL_Surface *charset, SDL_Texture *scrtex) {	//glowna funkcja gry
	SDL_Event event;
	int tick1, tick2, quit=0, points, redDotExist, endGame=0, gameOver; //zmienne
	double delta, moveTime, worldTime, move, speedUpTime, redDotTimer;
	char text[128];
	int czarny = SDL_MapRGB(screen->format, 0x00, 0x00, 0x00);
	int czerwony = SDL_MapRGB(screen->format, 0xFF, 0x00, 0x00);
	int niebieski = SDL_MapRGB(screen->format, 0x11, 0x11, 0xCC);
	int zielony = SDL_MapRGB(screen->format, 0x00, 0xFF, 0x00);
	int board_x = (SCREEN_WIDTH - BOARD_DIMENSION)/2;
	int board_y = (SCREEN_HEIGHT - BOARD_DIMENSION)/2;
	Snake *head;	//inicjalizacja struktur
    Snake *tail;
	BlueDot blueDot;
	RedDot redDot;
	BestScores bestScores[NUM_OF_BEST_SCORES];
    
	while(!endGame){	//petla gry

		ReadBestScores(bestScores);	//wczytanie najlepszych wynikow
		ResetGame(&head, &tail, &blueDot, &redDot, &points, &move, &moveTime, &speedUpTime, &redDotTimer, &redDotExist, &worldTime, &gameOver);	//resetowanie gry
		tick1 = SDL_GetTicks();	//poczatkowy czas

		while(!quit) {
			tick2 = SDL_GetTicks();	//aktualny czas
			delta = (tick2 - tick1) * 0.001;	//obliczenie czasu gry
			tick1 = tick2;	
			worldTime += delta;	//dodanie czasu do ogolnego czasu gry
			moveTime += delta;	//dodanie czasu do czasu ruchu
			speedUpTime += delta;	//dodanie czasu do czasu przyspieszenia gry
			SDL_FillRect(screen, NULL, czarny);
			DrawInfo(text, screen, charset, czerwony, niebieski, zielony, czarny, worldTime, points, move); //rysowanie informacji
			SDL_UpdateTexture(scrtex, NULL, screen->pixels, screen->pitch);
			SDL_RenderClear(renderer);
			SDL_RenderCopy(renderer, scrtex, NULL, NULL);
			//RENDER LOOP

			DrawSnake(renderer, board_x, board_y, head);	//rysowanie snake'a
			DrawBlueDot(renderer, blueDot, board_x, board_y);	//rysowanie niebieskiej kropki
			RedDotLogic(renderer, &redDot, head, &tail, &points, &redDotTimer, &redDotExist, board_x, board_y, delta, &move);	//logika czerwonej kropki
			if (moveTime >= move){	//ruch snake'a
				MoveSnake(head);
				moveTime = 0;
			} 
			if (speedUpTime >= SPEED_UP){	//przyspieszenie gry
				move *= SPEED_UP_VALUE;
				speedUpTime = 0;
			}
			if (CollisionWithSnake(head) == 1){	//przegrana
				 gameOver = 1;
				 quit = 1;
			}
			CollisionWithBlueDot(head, &blueDot, &tail, &points);	//kolizja z niebieska kropka
			DrawBoard(renderer, board_x, board_y);	//rysowanie planszy
			ColissionWithWall(head);		//kolizja ze sciana
		
			//RENDER LOOP
			SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
			SDL_RenderPresent(renderer);

			while(SDL_PollEvent(&event)) {	//obsluga klawiatury
				if(KeyPress( event, head) == 1){	//wyjscie z gry
					quit = 1;
					endGame = 1;
				}
				else if(KeyPress( event, head) == 2){	//nowa gra
					quit = 1;
					FreeSnake(head);	
				};
			};
		};
		if(gameOver == 1){	//przegrana
			FreeSnake(head);	
			UpdateBestScores(bestScores, points, renderer, screen, charset, scrtex);	//aktualizacja najlepszych wynikow
			SaveBestScores(bestScores);	//zapis najlepszych wynikow
			GameOver(renderer, screen, charset, scrtex, &endGame, points, bestScores);	//ekran przegranej
		}
		quit = 0;
	}
}

int Menu(SDL_Renderer *renderer, SDL_Surface *screen, SDL_Surface *charset, SDL_Texture *scrtex) {	//menu
    int quit = 0;
	srand(time(NULL));
    SDL_Event event;
	char text[128];
	int czarny = SDL_MapRGB(screen->format, 0x00, 0x00, 0x00);
	int zielony = SDL_MapRGB(screen->format, 0x00, 0xFF, 0x00);
	int czerwony = SDL_MapRGB(screen->format, 0xFF, 0x00, 0x00);
	int niebieski = SDL_MapRGB(screen->format, 0x11, 0x11, 0xCC);

    while (!quit) {
        SDL_FillRect(screen, NULL, czarny);
		DrawRectangle(screen, (SCREEN_WIDTH/2) - 130 , 20, 260, 36, zielony, niebieski);	//rysowanie menu
		DrawRectangle(screen, (SCREEN_WIDTH/2) - 70 , (SCREEN_HEIGHT/2) - 84, 140, 36, czerwony, niebieski);
		DrawRectangle(screen, (SCREEN_WIDTH/2) - 70 , (SCREEN_HEIGHT/2) - 36, 140, 36, czerwony, niebieski);
		
		sprintf(text, "Snake!");
		DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, 34, text, charset);

		sprintf(text, "Esc - wyjscie");
		DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, (SCREEN_HEIGHT/2) - 70, text, charset);
		sprintf(text, "N - Nowa gra");
		DrawString(screen, screen->w / 2 - strlen(text) * 8 / 2, (SCREEN_HEIGHT/2) - 22, text, charset);

		SDL_UpdateTexture(scrtex, NULL, screen->pixels, screen->pitch);
		SDL_RenderClear(renderer);
		SDL_RenderCopy(renderer, scrtex, NULL, NULL);
	

		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
		SDL_RenderPresent(renderer);

        while (SDL_PollEvent(&event)) {	//obsluga klawiatury
            if (event.type == SDL_KEYDOWN) {
                switch (event.key.keysym.sym) {
                    case SDLK_n:
                        return 1; 
                    case SDLK_ESCAPE:
                        return 0; 
                }
            }
            else if (event.type == SDL_QUIT) {
                return 0;
            }
        }
    }
    return 0;
}

#ifdef __cplusplus
extern "C"
#endif

int main(int argc, char **argv) {	//glowna funkcja
	SDL_Window *window;	//inicjalizacja okna
	SDL_Renderer *renderer;	//inicjalizacja renderera
	SDL_Surface *screen, *charset;	//inicjalizacja powierzchni
	SDL_Texture *scrtex;	//inicjalizacja tekstury

	if(SDL_Init(SDL_INIT_EVERYTHING) != 0) {	//inicjalizacja SDL
		printf("SDL_Init error: %s\n", SDL_GetError());
		return 1;
		}

	int rc = SDL_CreateWindowAndRenderer(SCREEN_WIDTH, SCREEN_HEIGHT, 0, &window, &renderer);	//stworzenie okna i renderera
	if(rc != 0) {
		SDL_Quit();
		printf("SDL_CreateWindowAndRenderer error: %s\n", SDL_GetError());
		return 1;
		};
	

	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);	//Rzeczy do SDLA z templatki
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
	SDL_RenderSetLogicalSize(renderer, SCREEN_WIDTH, SCREEN_HEIGHT);
	SDL_SetWindowTitle(window, "Snake");

	screen = SDL_CreateRGBSurface(0, SCREEN_WIDTH, SCREEN_HEIGHT, 32,
	                              0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);

	scrtex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
	                           SDL_TEXTUREACCESS_STREAMING,
	                           SCREEN_WIDTH, SCREEN_HEIGHT);
	SDL_ShowCursor(SDL_DISABLE);

	charset = SDL_LoadBMP("./cs8x8.bmp");
	if(charset == NULL) {
		printf("SDL_LoadBMP(cs8x8.bmp) error: %s\n", SDL_GetError());
		SDL_FreeSurface(screen);
		SDL_DestroyTexture(scrtex);
		SDL_DestroyWindow(window);
		SDL_DestroyRenderer(renderer);
		SDL_Quit();
		return 1;
		};

	SDL_SetColorKey(charset, true, 0x000000);
	
	if(Menu(renderer, screen, charset, scrtex) == 1) {	//menu i wybor wejscia do gry
		game(renderer, screen, charset, scrtex);
	}
		
	SDL_FreeSurface(charset);	//czyszczenie pamieci	
	SDL_FreeSurface(screen);
	SDL_DestroyTexture(scrtex);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
	};



