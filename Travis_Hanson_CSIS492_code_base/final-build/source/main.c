/**
 * CSIS 349 Senior Seminar Project
 * Author: Travis Hanson
 *
 * A port of the game MINESWEEPER for the Nintendo Gameboy Advance.
 * Using the devkitPro toolkit to define functions and complie source
 * code into a .gba file playable on an emulator or original hardware.
 *
 * WORK IN PROGRESS
 */

// #include <gba_video.h>
// #include <gba_interrupt.h>
// #include <gba_systemcalls.h>
// #include <gba_input.h>
#include <tonc.h>

#include <stdlib.h>
#include <string.h>

#include "images.h"
// #include "input.h"

// Address of
#define MEM_VRAM 0x06000000

// Define screen resolution
#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 160

// The width in pixels of the board's grid
#define BORDER_WIDTH 2

// The top left corner of tile (0,0)'s pixel location
#define BOARD_START_X 66
#define BOARD_START_Y 5

// The top left corner of the grid's pixel location
#define GRID_START_X (BOARD_START_X - BORDER_WIDTH)
#define GRID_START_Y (BOARD_START_Y - BORDER_WIDTH)

// pixel info for marker counter
#define MARK_CNT_START_X 39
#define MARK_CNT_START_Y 69
#define MARK_CNT_HEIGHT 8
#define MARK_CNT_WIDTH 18

// pixel info for the WINNER pop-up
#define ENDSCREEN_X 97
#define ENDSCREEN_Y 55
#define ENDSCREEN_HEIGHT 50
#define ENDSCREEN_WIDTH 107

// The pixel info for the timer digits
#define TENS_MIN_X 15
#define TENS_MIN_Y 49

#define ONES_MIN_X 25
#define ONES_MIN_Y 49

#define TENS_SEC_X 39
#define TENS_SEC_Y 49

#define ONES_SEC_X 49
#define ONES_SEC_Y 49

#define TIMER_DIGIT_SIZE 8

// The height and width in pixels of a tile
#define TILE_SIZE 17

// The height and width in pixels of a tile including the border around it,
// also the size of the selector.
#define TILE_SIZE_WITH_BORDER (TILE_SIZE + (2 * BORDER_WIDTH))

// The number of columns the board has
#define NUMBER_OF_COLUMNS 9

// The number of rows the board has
#define NUMBER_OF_ROWS 8

// Changes the value at pixel x, y to the inputted 15-bit hex color
void drawPixel(int x, int y, int color)
{
  m3_mem[x][y] = color;
}

// Takes an image array, its height and width, and the location it will be drawn
// at as input and draws the image to the screen.
void drawImg(const unsigned short image[], int height, int width, int x, int y)
{
  for (int row = 0; row < height; row++)
  {
    for (int col = 0; col < width; col++)
    {
      // use x and y to adjust the location the image is drawn at.
      // "row * width + col" gets the hex code from the image array
      if (image[row * width + col] != 0x0000)
      {
        drawPixel(row + y, col + x, image[row * width + col]);
      }
    }
  }
}

// Each tile is one cell of the board.
struct Tile
{
  int row;
  int col;
  bool isHidden; // If the tile has been revealed by the player
  bool hasMine;  // If the tile has a mine under it
  bool isMarked; // If the tile has been marked by the player
  int adjMines;  // The number of mines adjacent to a tile.
};

// The position of a bomb on the board, randomly generated.
struct Position
{
  int row;
  int col;
};

// The position of the selector on the board.
struct Selector
{
  int row;
  int col;
  int prevRow;
  int prevCol;
};

// The active selector. Starts at (0,0)
struct Selector c_selector = {0, 0, 0, 0};

// The 2D array of tiles that represents the board. board[row#][column#]
struct Tile board[NUMBER_OF_ROWS][NUMBER_OF_COLUMNS];

// Whether or not the game is active
bool gameRunning = false;

// The number of mines
int numOfMines = 11;

// The number of markers the player has left.
int numOfMarkers = 11;

// The number of tiles that havent been uncovered by the player.
// When this reaches 0, the player wins.
int tilesRemaining;

// Number of seconds on the timer.
int seconds = 0;

void drawSelector()
{
  int pixel_x = GRID_START_X + (c_selector.col * (TILE_SIZE + BORDER_WIDTH));
  int pixel_y = GRID_START_Y + (c_selector.row * (TILE_SIZE + BORDER_WIDTH));

  drawImg(selector, TILE_SIZE_WITH_BORDER, TILE_SIZE_WITH_BORDER,
          pixel_x, pixel_y);
}

void clearPrevSelector()
{
  int pixel_x = GRID_START_X + (c_selector.prevCol * (TILE_SIZE + BORDER_WIDTH));
  int pixel_y = GRID_START_Y + (c_selector.prevRow * (TILE_SIZE + BORDER_WIDTH));

  drawImg(clearedSelector, TILE_SIZE_WITH_BORDER, TILE_SIZE_WITH_BORDER,
          pixel_x, pixel_y);
}

// Returns a random integer x where 0 <= x < max
int randomInt(int max)
{
  return rand() % (max);
}

// Check if two positions have the same x and y values
bool positionMatch(struct Position a, struct Position b)
{
  return a.row == b.row && a.col == b.col;
}

// Check if the input position is already in the position array
bool checkPositionsArray(struct Position *arr, struct Position input, int numberOfMines)
{
  for (int i = 0; i < numberOfMines; i++)
  {
    if (positionMatch(arr[i], input))
    {
      return true; // Input is already in the array
    }
  }
  return false; // Input is not already in the array
}

// Places the mines on the board and gives each tile without a mine an adjacent
// mine value based on the 8 tiles surrounding it.
void createBoard(int numberOfMines)
{
  // The array containing the positions of the mines
  struct Position positions[numberOfMines];

  // Fill the array with positions that would be off the board.
  // This way, when the check is made to see if a mine is already
  // at a position, it won't possibly match, because a position
  // off the board will not be generated. This avoids the error of
  // comparing a newly generated postion with one from the positions
  // list before any have been generated.
  struct Position emptyPos = {NUMBER_OF_ROWS + 1, 0};
  for (int i = 0; i < numberOfMines; i++)
  {
    positions[i] = emptyPos;
  }

  int mines_placed = 0;

  // Populate positions array with the locations of numberOfMines mines
  while (mines_placed < numberOfMines)
  {
    // Create a new random position
    struct Position newPos = {randomInt(NUMBER_OF_ROWS), randomInt(NUMBER_OF_COLUMNS)};

    // if the generated postion is not already in the positions array
    // (it doesn't already have a mine) add it to the array and
    // increment mines_placed.
    if (checkPositionsArray(positions, newPos, numberOfMines) == false)
    {
      positions[mines_placed] = newPos;
      mines_placed++;
    }
  }

  // For each position in the mine positions array, assign the corresponding
  // tile on the board to have a mine.
  for (int i = 0; i < numberOfMines; i++)
  {
    board[positions[i].row][positions[i].col].hasMine = true;
  }

  // For each tile, check the 8 tiles surrounding a tile to get the number
  // of mines adjacent to the tile
  for (int row = 0; row < NUMBER_OF_ROWS; row++)
  {
    for (int col = 0; col < NUMBER_OF_COLUMNS; col++)
    {
      board[row][col].isHidden = true;
      board[row][col].isMarked = false;

      if (board[row][col].hasMine == false)
      {

        int adjMines = 0;

        // Check 3 tiles above
        if (row - 1 >= 0)
        {
          if (col - 1 >= 0 && board[row - 1][col - 1].hasMine)
          {
            adjMines++;
          }

          if (board[row - 1][col].hasMine)
          {
            adjMines++;
          }

          if (col + 1 < NUMBER_OF_COLUMNS && board[row - 1][col + 1].hasMine)
          {
            adjMines++;
          }
        }

        // Check left center tile
        if (col - 1 >= 0 && board[row][col - 1].hasMine)
        {
          adjMines++;
        }

        // Check right center tile
        if (col + 1 < NUMBER_OF_COLUMNS && board[row][col + 1].hasMine)
        {
          adjMines++;
        }

        // Check 3 tiles below
        if (row + 1 < NUMBER_OF_ROWS)
        {
          // left
          if (col - 1 >= 0 && board[row + 1][col - 1].hasMine)
          {
            adjMines++;
          }

          // middle
          if (board[row + 1][col].hasMine)
          {
            adjMines++;
          }

          // right
          if (col + 1 < NUMBER_OF_COLUMNS && board[row + 1][col + 1].hasMine)
          {
            adjMines++;
          }
        }
        board[row][col].adjMines = adjMines;
      }
    }
  }

  //     col→   0      1      2      3      4      5      6      7      8
  // row↓
  //   0     [0][0] [0][1] [0][2] [0][3] [0][4] [0][5] [0][6] [0][7] [0][8],
  //   1     [1][0] [1][1] [1][2] [1][3] [1][4] [1][5] [1][6] [1][7] [1][8],
  //   2     [2][0] [2][1] [2][2] [2][3] [2][4] [2][5] [2][6] [2][7] [2][8],
  //   3     [3][0] [3][1] [3][2] [3][3] [3][4] [3][5] [3][6] [3][7] [3][8],
  //   4     [4][0] [4][1] [4][2] [4][3] [4][4] [4][5] [4][6] [4][7] [4][8],
  //   5     [5][0] [5][1] [5][2] [5][3] [5][4] [5][5] [5][6] [5][7] [5][8],
  //   6     [6][0] [6][1] [6][2] [6][3] [6][4] [6][5] [6][6] [6][7] [6][8],
  //   7     [7][0] [7][1] [7][2] [7][3] [7][4] [7][5] [7][6] [7][7] [7][8],
}

// Declaration so it can be used in revealNeighbors
void uncoverTile(int row, int col);

void revealNeighbors(int row, int col)
{
  // Check 3 tiles above
  if (row - 1 >= 0)
  {
    // left
    if (col - 1 >= 0 &&
        board[row - 1][col - 1].hasMine == false)
    {
      uncoverTile(row - 1, col - 1);
    }

    // middle
    if (board[row - 1][col].hasMine == false)
    {
      uncoverTile(row - 1, col);
    }

    // right
    if (col + 1 < NUMBER_OF_COLUMNS && board[row - 1][col + 1].hasMine == false)
    {
      uncoverTile(row - 1, col + 1);
    }
  }

  // Check left center tile
  if (col - 1 >= 0 && board[row][col - 1].hasMine == false)
  {
    uncoverTile(row, col - 1);
  }

  // Check right center tile
  if (col + 1 < NUMBER_OF_COLUMNS && board[row][col + 1].hasMine == false)
  {
    uncoverTile(row, col + 1);
  }

  // Check 3 tiles below
  if (row + 1 < NUMBER_OF_ROWS)
  {
    // left
    if (col - 1 >= 0 && board[row + 1][col - 1].hasMine == false)
    {
      uncoverTile(row + 1, col - 1);
    }

    // middle
    if (board[row + 1][col].hasMine == false)
    {
      uncoverTile(row + 1, col);
    }

    // right
    if (col + 1 < NUMBER_OF_COLUMNS && board[row + 1][col + 1].hasMine == false)
    {
      uncoverTile(row + 1, col + 1);
    }
  }
}

// Reveal the tile
void uncoverTile(int row, int col)
{
  if (board[row][col].isHidden)
  {
    // int row = c_selector.row;
    // int col = c_selector.col;

    if (board[row][col].isMarked == false)
    {
      int draw_x = BOARD_START_X + (col * (TILE_SIZE + BORDER_WIDTH));
      int draw_y = BOARD_START_Y + (row * (TILE_SIZE + BORDER_WIDTH));

      // Set the tile to revealed
      board[row][col].isHidden = false;
      tilesRemaining--;

      // Draw the uncovered tile based on its adjMines value.
      switch (board[row][col].adjMines)
      {
      case 0:
        if (board[row][col].hasMine)
        {
          // When a mine is clicked, reveal all other mines
          // and end the game.
          for (int r = 0; r < NUMBER_OF_ROWS; r++)
          {
            for (int c = 0; c < NUMBER_OF_COLUMNS; c++)
            {
              if (board[r][c].hasMine)
              {
                int draw_x = BOARD_START_X + (c * (TILE_SIZE + BORDER_WIDTH));
                int draw_y = BOARD_START_Y + (r * (TILE_SIZE + BORDER_WIDTH));
                drawImg(mine, TILE_SIZE, TILE_SIZE, draw_x, draw_y);
              }
            }
          }
          gameRunning = false; // End the game
        }
        else
        {
          // When a "zero" tile is clicked, reveal the other non-mine tiles around it.
          drawImg(zero, TILE_SIZE, TILE_SIZE, draw_x, draw_y);
          revealNeighbors(row, col);
        }
        break;
      case 1:
        drawImg(one, TILE_SIZE, TILE_SIZE, draw_x, draw_y);
        break;
      case 2:
        drawImg(two, TILE_SIZE, TILE_SIZE, draw_x, draw_y);
        break;
      case 3:
        drawImg(three, TILE_SIZE, TILE_SIZE, draw_x, draw_y);
        break;
      case 4:
        drawImg(four, TILE_SIZE, TILE_SIZE, draw_x, draw_y);
        break;
      case 5:
        drawImg(five, TILE_SIZE, TILE_SIZE, draw_x, draw_y);
        break;
      case 6:
        drawImg(six, TILE_SIZE, TILE_SIZE, draw_x, draw_y);
        break;
      case 7:
        drawImg(seven, TILE_SIZE, TILE_SIZE, draw_x, draw_y);
        break;
      case 8:
        drawImg(eight, TILE_SIZE, TILE_SIZE, draw_x, draw_y);
        break;
      }
    }
  }
}

// Update the on screen marker count
void updateMarkerCount()
{
  switch (numOfMarkers)
  {
  case 0:
    drawImg(m0, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 1:
    drawImg(m1, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 2:
    drawImg(m2, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 3:
    drawImg(m3, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 4:
    drawImg(m4, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 5:
    drawImg(m5, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 6:
    drawImg(m6, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 7:
    drawImg(m7, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 8:
    drawImg(m8, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 9:
    drawImg(m9, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 10:
    drawImg(m10, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 11:
    drawImg(m11, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 12:
    drawImg(m12, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 13:
    drawImg(m13, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 14:
    drawImg(m14, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 15:
    drawImg(m15, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 16:
    drawImg(m16, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 17:
    drawImg(m17, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 18:
    drawImg(m18, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 19:
    drawImg(m19, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  case 20:
    drawImg(m19, MARK_CNT_HEIGHT, MARK_CNT_WIDTH,
            MARK_CNT_START_X, MARK_CNT_START_Y);
    break;
  }
}

// mark the tile
void markTile()
{
  int row = c_selector.row;
  int col = c_selector.col;

  if (board[row][col].isHidden == true)
  {
    int draw_x = BOARD_START_X + (col * (TILE_SIZE + BORDER_WIDTH));
    int draw_y = BOARD_START_Y + (row * (TILE_SIZE + BORDER_WIDTH));

    if (board[row][col].isMarked == false && numOfMarkers > 0)
    {
      // Mark a tile
      board[row][col].isMarked = true;
      numOfMarkers--;
      updateMarkerCount();
      drawImg(marked, TILE_SIZE, TILE_SIZE, draw_x, draw_y);
    }
    else if (board[row][col].isMarked)
    {
      // Remove mark from a tile
      board[row][col].isMarked = false;
      numOfMarkers++;
      updateMarkerCount();
      drawImg(unmarked, TILE_SIZE, TILE_SIZE, draw_x, draw_y);
    }
  }
}

void updateTimer()
{
  seconds++;
  int mins = seconds / 60;
  int min_tens = mins / 10; // Minute tens column
  int min_ones = mins % 10; // Minute ones column
  int secs = seconds % 60;
  int sec_tens = secs / 10; // Seconds tens column
  int sec_ones = secs % 10; // seconds ones column

  const unsigned short *timer_images[10] = {c0, c1, c2, c3, c4, c5, c6, c7, c8, c9};

  int size = TIMER_DIGIT_SIZE;

  if (min_tens > 0)
  {
    drawImg(timer_images[min_tens], size, size, TENS_MIN_X, TENS_MIN_Y);
  }
  drawImg(timer_images[min_ones], size, size, ONES_MIN_X, ONES_MIN_Y);
  drawImg(timer_images[sec_tens], size, size, TENS_SEC_X, TENS_SEC_Y);
  drawImg(timer_images[sec_ones], size, size, ONES_SEC_X, ONES_SEC_Y);
}

// Initializes the game board and chooses a starting location.
void startGame()
{
  // Choose a random tile with no mine and no adjacent mines (a zero tile).
  // Uncover all zero tiles that connect to it and any...

  drawImg(background, SCREEN_HEIGHT, SCREEN_WIDTH, 0, 0);
  memset(board, 0, sizeof(board));
  createBoard(numOfMines);

  numOfMarkers = numOfMines;
  updateMarkerCount();

  tilesRemaining = (NUMBER_OF_COLUMNS * NUMBER_OF_ROWS) - numOfMines;

  int start_row;
  int start_col;

  do
  {
    start_row = randomInt(8);
    start_col = randomInt(9);

  } while (board[start_row][start_col].adjMines > 0 ||
           board[start_row][start_col].hasMine == true);

  c_selector.row = start_row;
  c_selector.col = start_col;

  drawSelector();

  seconds = 0;

  gameRunning = true;

  uncoverTile(c_selector.row, c_selector.col);
}

int main(void)
{
  irq_init(NULL);
  irq_add(II_VBLANK, NULL);

  int frame = 1;

  // Set GBA to video mode 3 (a Bitmap mode)
  REG_DISPCNT = DCNT_MODE3 | DCNT_BG2;

  // Initalize background grid
  drawImg(background, SCREEN_HEIGHT, SCREEN_WIDTH, 0, 0);

  // Repeats while game is running
  while (1)
  {
    VBlankIntrWait();

    key_poll();

    if (key_hit(KEY_START))
    {
      srand(frame);
      startGame();
    }

    if (tilesRemaining < 1 && gameRunning == true)
    {
      gameRunning = false;
      drawImg(winner, ENDSCREEN_HEIGHT, ENDSCREEN_WIDTH,
              ENDSCREEN_X, ENDSCREEN_Y);
    }

    if (gameRunning)
    {
      if (key_hit(KEY_UP) && c_selector.row > 0)
      {
        c_selector.prevRow = c_selector.row;
        c_selector.prevCol = c_selector.col;

        c_selector.row -= 1;
        clearPrevSelector();
        drawSelector();
      }

      if (key_hit(KEY_RIGHT) && !key_held(KEY_START) && c_selector.col < NUMBER_OF_COLUMNS - 1)
      {
        c_selector.prevRow = c_selector.row;
        c_selector.prevCol = c_selector.col;
        c_selector.col += 1;
        clearPrevSelector();
        drawSelector();
      }

      if (key_hit(KEY_DOWN) && c_selector.row < NUMBER_OF_ROWS - 1)
      {
        c_selector.prevRow = c_selector.row;
        c_selector.prevCol = c_selector.col;
        c_selector.row += 1;
        clearPrevSelector();
        drawSelector();
      }

      if (key_hit(KEY_LEFT) && c_selector.col > 0)
      {
        c_selector.prevRow = c_selector.row;
        c_selector.prevCol = c_selector.col;
        c_selector.col -= 1;
        clearPrevSelector();
        drawSelector();
      }

      // Uncover tile
      if (key_hit(KEY_A))
      {
        uncoverTile(c_selector.row, c_selector.col);
      }

      // Mark tile
      if (key_hit(KEY_B))
      {
        markTile();
      }
    }

    // increment the frame counter and reset it at 900
    if (frame < 900)
    {
      frame++;
    }
    else
    {
      frame = 1;
    }

    if (frame % 60 == 0 && gameRunning)
    {
      updateTimer();
    }
  }
}
