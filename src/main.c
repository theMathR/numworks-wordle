#include <eadk.h>
#include <stdio.h>
#include <string.h>

const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Wordle";
const uint32_t eadk_api_level  __attribute__((section(".rodata.eadk_api_level"))) = 0;

#define INCBIN_PREFIX
#define INCBIN_STYLE INCBIN_STYLE_SNAKE
#include "incbin.h"
INCBIN(char, word_list, "src/word_list.txt");

char answer[6];
int answer_letter_count[26];
int guess_count;
int char_count;
char guess[5];
bool game_over;

// Check if guess is in the word list
// Could be heavily optimized but oh well
bool check_guess() {
    for (int word_index=0; word_index<word_list_size; word_index+=6) {
        for (int letter_index=0; letter_index<5; letter_index++) {
            char letter = word_list_data[word_index+letter_index];
            if ('A' <= letter && letter <= 'Z') letter += 'a'-'A'; // If letter is capitalized undo that
            if (guess[letter_index] != letter) break;
            else if (letter_index==4) return true;
        }
    }
    return false;
}

// Display a letter
// Use " " for a blank square
// If background color is white a gray border is added
void draw_char(char character, int line, int row, eadk_color_t background_color) {
    int x = 80 + row * 32;
    int y = 24 + line * 32;
    if (character != ' ') character += 'A'-'a';
    const char string[2] = {character, 0}; // Capitalize it
    if (background_color == eadk_color_white) {
        eadk_display_push_rect_uniform((eadk_rect_t){x, y, 30, 30}, character!=' '?0x8451:0xd6bb); // Dark or light gray
        eadk_display_push_rect_uniform((eadk_rect_t){x+2, y+2, 26, 26}, background_color);
        eadk_display_draw_string(string, (eadk_point_t){x+10,y+7}, true, eadk_color_black, background_color);
    } else {
        eadk_display_push_rect_uniform((eadk_rect_t){x, y, 30, 30}, background_color);
        eadk_display_draw_string(string, (eadk_point_t){x+10,y+7}, true, eadk_color_white, background_color);
    }
}


void reset_game() {
    // Select a random answer
    // Possible answers start with an uppercase letter in the word list
    answer[0] = 'a';
    while (!('A' <= answer[0] && answer[0] <= 'Z')) {
        memcpy(answer, &word_list_data[eadk_random()%(word_list_size/6)*6], 5*sizeof(char));
    }
    answer[0] += 'a' - 'A'; // Uncapitalize word
    answer[5] = 0; // Null-terminate it to print it later

    // Count the appearance of each letter in the answer
    memset(answer_letter_count, 0, 26*sizeof(int));
    for (int i=0;i<5;i++) {
        answer_letter_count[answer[i]-'a']++;
    }

    guess_count = 0;
    char_count = 0;
    game_over = false;

    // Draw the grid
    eadk_display_push_rect_uniform(eadk_screen_rect, eadk_color_white);
    for (int line = 0; line<6; line++) {
        for (int row = 0; row<5; row++) {
            draw_char(' ', line, row, eadk_color_white);
        }
    }
}

int main(int argc, char * argv[]) {
    reset_game();

    while (true) {
        eadk_keyboard_state_t keyboard = 0;
        while (!keyboard) keyboard = eadk_keyboard_scan(); // Wait for a key to be pressed

        // If HOME is pressed stop app
        if (eadk_keyboard_key_down(keyboard, eadk_key_home)) return 0;

        if (game_over) {
            if (eadk_keyboard_key_down(keyboard, eadk_key_ok) || eadk_keyboard_key_down(keyboard, eadk_key_exe)) {
                reset_game();
            }
            while (eadk_keyboard_scan()) {} // Wait for all keys to be released
            continue;
        }

        if (eadk_keyboard_key_down(keyboard, eadk_key_backspace) && char_count > 0){
            char_count--;
            draw_char(' ', guess_count, char_count, eadk_color_white);
        }

        if (char_count == 5) { // If guess is full
            if (eadk_keyboard_key_down(keyboard, eadk_key_ok) || eadk_keyboard_key_down(keyboard, eadk_key_exe)) {
                if (check_guess(guess)) {
                    int letter_count[26] = {0};
                    int correct_letters = 0;
                    for (int i=0;i<5;i++) {
                        if (guess[i] == answer[i]) letter_count[guess[i]-'a']++; // We already count letters in the correct place
                    }
                    for (int i=0;i<5;i++) {
                        eadk_color_t color = 0x7bef; // Gray

                        // Count appearance of letter in guess
                        letter_count[guess[i]-'a']++;

                        if (guess[i] == answer[i]) {
                            color = 0x6d4c; // Green
                            correct_letters++;
                            letter_count[guess[i]-'a']--;
                        }
                        else if (letter_count[guess[i]-'a'] <= answer_letter_count[guess[i]-'a']) { // If letter is in answer and isn't already counted
                            color = 0xc58b; // Orange
                        }

                        draw_char(guess[i], guess_count, i, color);
                        eadk_timing_msleep(200);
                    }

                    guess_count++;
                    char_count = 0;
                    if (correct_letters == 5) {
                        eadk_display_draw_string("You won!", (eadk_point_t){160-8/2*10,3}, true, eadk_color_black, eadk_color_white);
                        game_over=true;
                    }
                    else if (guess_count==6) {
                        char string[] = "You lost! Answer was ?????";
                        for (int i=0; i<5; i++) {
                            string[i+21] = answer[i]-'a'+'A';
                        }
                        eadk_display_draw_string(string, (eadk_point_t){160-26/2*10,3}, true, eadk_color_black, eadk_color_white);
                        game_over=true;
                    }
                } else {
                    // Shake word
                    eadk_color_t word_display[(32*5+4) * 32];
                    eadk_display_pull_rect((eadk_rect_t){80 - 2, 24 + guess_count * 32, 32*5+4, 32}, word_display);
                    for (int i=0; i<5; i++) {
                        eadk_display_push_rect((eadk_rect_t){80 - 2 + 4 * (i%2) - 2, 24 + guess_count * 32, 32*5+4, 32}, word_display);
                        eadk_timing_msleep(50);
                    }
                    eadk_display_push_rect((eadk_rect_t){80 - 2, 24 + guess_count * 32, 32*5+4, 32}, word_display);
                }
            }
        } else {
            // Check if letters are inputted
            // The exp key corresponds to the letter A, the next key to B and so on
            // Each bit of keyboard says if the corresponding key is pressed
            keyboard >>= (uint8_t)eadk_key_exp;
            for (char new_char='a'; new_char <= 'z'; new_char++) {
                if (keyboard & 1) { // If key is pressed
                    guess[char_count] = new_char;
                    draw_char(new_char, guess_count, char_count, eadk_color_white);
                    char_count++;
                    break;
                }
                keyboard >>= 1; // Next key
                if (new_char == 'q' || new_char == 'v') keyboard >>= 1; // For some reason some bits are skipped??? Check eadk.h for that
            }
        }

        while (eadk_keyboard_scan()) {} // Wait for all keys to be released
    }
}
