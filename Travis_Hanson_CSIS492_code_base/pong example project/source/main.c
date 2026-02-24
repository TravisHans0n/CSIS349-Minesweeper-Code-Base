
#include <gba_video.h>
#include <gba_interrupt.h>
#include <gba_systemcalls.h>
#include <gba_input.h>

#define MEM_VRAM		0x06000000
#define SCREEN_WIDTH	240
#define SCREEN_HEIGHT	160

typedef u16 			M3LINE[SCREEN_WIDTH];
#define m3_mem			((M3LINE*)MEM_VRAM)

struct rect {
	int x;
	int y;
	int width;
	int height;
	int velocityX;
	int velocityY;
	int prevX;
	int prevY;
};

void drawPixel(int x, int y, int color) {
	m3_mem[y][x] = color; 
}

void drawRect(struct rect* cRect) {
	for (int i=cRect->x; i < cRect->x + cRect->width; i++) {
		for (int j = cRect->y; j < cRect->y + cRect->height; j++) {
			drawPixel(i, j, 0x7FFF);
		}
	}
}

void clearPrevious(struct rect* cRect) {
	for (int i=cRect->prevX; i < cRect->prevX + cRect->width; i++) {
		for (int j = cRect->prevY; j < cRect->prevY + cRect->height; j++) {
			drawPixel(i, j, 0x0000);
		}
	}
}

int main(void) {
	irqInit();
	irqEnable(IRQ_VBLANK);

	// Set GBA to mode 3 (a Bitmap mode)
	SetMode( MODE_3 | BG2_ON );

	struct rect humanPlayer;
	humanPlayer.x = 1;
	humanPlayer.y = SCREEN_HEIGHT/2 - 24/2;
	humanPlayer.prevX = humanPlayer.x;
	humanPlayer.prevY = humanPlayer.y;
	humanPlayer.width = 8;
	humanPlayer.height = 24;
	humanPlayer.velocityX = 0;
	humanPlayer.velocityY = 0;

	struct rect computerPlayer;
	computerPlayer.x = SCREEN_WIDTH - 8 - 1;
	computerPlayer.y = SCREEN_HEIGHT/2 - 24/2;
	computerPlayer.prevX = computerPlayer.x;
	computerPlayer.prevY = computerPlayer.y;
	computerPlayer.width = 8;
	computerPlayer.height = 24;
	computerPlayer.velocityX = 0;
	computerPlayer.velocityY = 0;

	struct rect ball;
	ball.x = SCREEN_WIDTH/2 - 8/2;
	ball.y = SCREEN_HEIGHT/2 - 8/2;
	ball.prevX = ball.x;
	ball.prevY = ball.y;
	ball.width = 8;
	ball.height = 8;
	ball.velocityX = 0;
	ball.velocityY = 0;

	// draw center line
	for (int i=0; i<SCREEN_HEIGHT; i++) {
		drawPixel(SCREEN_WIDTH/2, i, 0x7FFF);
	}

	
	// Repeats constantly while game is running
	while (1) {
		VBlankIntrWait();

		// input
		scanKeys();
		int keys_pressed = keysDown();
		int keys_released = keysUp();
	
		if ((keys_released & KEY_UP) || (keys_released & KEY_DOWN)) {
			//if up or down released -> velocity = 0
			humanPlayer.velocityY = 0;
		}
		if ((keys_pressed & KEY_UP) && humanPlayer.y >= 0) {
			//Move up
			humanPlayer.velocityY = -2;
		}
		if ((keys_pressed & KEY_DOWN) && humanPlayer.y <= SCREEN_HEIGHT - 
			humanPlayer.height) {
			//Move down
			humanPlayer.velocityY = 2;
		}
		// If pressed when at top or bottom of the screen, don't move
		if ((humanPlayer.y <= 0 && humanPlayer.velocityY < 0) || 
			((humanPlayer.y >= SCREEN_HEIGHT - humanPlayer.height) && 
			humanPlayer.velocityY > 0)) {
				humanPlayer.velocityY = 0;
			}

		humanPlayer.y += humanPlayer.velocityY;
		
		
		// Clear Previous
		clearPrevious(&ball);
		clearPrevious(&humanPlayer);
		clearPrevious(&computerPlayer);
		

		drawRect(&humanPlayer);
		drawRect(&computerPlayer);
		drawRect(&ball);

		humanPlayer.prevX = humanPlayer.x;
		humanPlayer.prevY = humanPlayer.y;
	}
}


