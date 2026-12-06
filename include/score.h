#ifndef SCORE_H
#define SCORE_H

#include "cli.h"

#define SCORE_DEFAULT_FILE      "scores.txt"

#define SCORE_DATE_LEN          20          // YYYY-MM-DD HH-MM\0

#define SCORE_MAX_NUM           64

/**
 * @brief One games score record
 */
typedef struct {
    char player_name[CLI_MAX_NAME_LEN];
    int score;
    char timestamp[SCORE_DATE_LEN];
} Score_t;

/**
 * @brief Appends a new record to the text file
 * 
 * @param filepath      The text file's path
 * @param player_name   A player's name
 * @param score         The player's score
 * @return              True if file writing was successful
 */
bool score_append(const char *filepath, const char *player_name, int score);

/**
 * @brief Reads and sorts descending the records
 * 
 * @param filepath      The txt file's path
 * @param scores        Output: the sorted records
 * @param max_scores    The output arrays capacity
 * @return              Num of readed records
 */
size_t score_load_sorted(const char *filepath, Score_t *scores, size_t max_scores);

/**
 * @brief Reads the best score from the file
 * 
 * @param filepath  The txt file's path
 * @return          The score of the highest score
 */
int score_get_best(const char *filepath);

/**
 * @brief Prints the top N scores
 * 
 * @param filepath The txt file's path
 * @param top_n     Number of printed scores
 */
void score_print_table(const char *filepath, size_t top_n);

#endif