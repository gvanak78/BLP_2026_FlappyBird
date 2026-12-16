#include "score.h"
#include "cli.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>


/**
 * @brief Compare function for qsort()
 * 
 * @param a First record
 * @param b Second record
 * @return Negativ if a > b, positive if b > a, 0 if ==
 */
static int compare_records_desc(const void *a, const void *b)
{
    const Score_t *sa = (const Score_t*)a;
    const Score_t *sb = (const Score_t*)b;

    if (sa->score != sb->score) {
        return (sa->score > sb->score) ? -1 : 1;
    }

    return strcmp(sb->timestamp, sa->timestamp);
}

/**
 * @brief Process a line from file
 * 
 * @param line  The raw line
 * @param score The score structure
 * @return      True if the process was successful
 */
static bool score_lineToScore(char *line, Score_t *score)
{
    if (line == NULL || score == NULL) {
        return false;
    }
    
    char *t = strtok(line, ";");
    snprintf(score->player_name, sizeof(score->player_name), "%s", (t[0] != '\0') ? t : CLI_DEFAULT_PLAYER);

    t = strtok(NULL, ";");
    sscanf(t, "%d", &(score->score));

    t = strtok(NULL, "\r\n\0");
    snprintf(score->timestamp, sizeof(score->timestamp), "%s", t);

    return true;
}

bool score_append(const char *filepath, const char *player_name, int score)
{
    if (filepath == NULL || filepath[0] == '\0') {
        return false;
    }

    FILE *f = fopen(filepath, "a");
    if (f == NULL) {
        return false;
    }

    char nameToW[CLI_MAX_NAME_LEN];
    const char *src_name = (player_name != NULL && player_name[0] != '\0') ? player_name : CLI_DEFAULT_PLAYER;
    snprintf(nameToW, sizeof(nameToW), "%s", src_name);
    for (size_t i = 0; nameToW[i] != '\0'; i++) {
        if (nameToW[i] == ';' || nameToW[i] == '\n' || nameToW[i] == '\r') {
            nameToW[i] = '_';
        }
    }

    char timeToW[SCORE_DATE_LEN] = "0000-00-00 00:00";
    time_t now = time(NULL);
    struct tm tm_now;
    if (now != (time_t)-1 && localtime_r(&now, &tm_now) != NULL) {
        strftime(timeToW, sizeof(timeToW), "%Y-%m-%d %H:%M", &tm_now);
    }

    int scoreToW = (score < 0) ? 0 : score;
    int written = fprintf(f, "%s;%d;%s\n", nameToW, scoreToW, timeToW);

    if (fclose(f) != 0 || written < 0) {
        return false;
    }

    return true;
}

size_t score_load_sorted(const char *filepath, Score_t *scores, size_t max_scores)
{
    if (filepath == NULL || scores == NULL || max_scores == 0 || max_scores > SCORE_MAX_NUM) {
        return 0;
    }

    FILE *f = fopen(filepath, "r");
    if (f == NULL) {
        return 0;
    }

    Score_t buffer[SCORE_MAX_NUM];

    size_t cnt = 0;
    char line[256];
    while (cnt < SCORE_MAX_NUM && fgets(line, sizeof(line), f) != NULL) {
        if (score_lineToScore(line, &buffer[cnt])) {
            cnt++;
        }
    }
    fclose(f);

    if (cnt > 1) {
        qsort(buffer, cnt, sizeof(Score_t), compare_records_desc);
    }

    size_t copy_cnt = (cnt < max_scores) ? cnt : max_scores;
    memcpy(scores, buffer, copy_cnt * sizeof(Score_t));

    return copy_cnt;
}

int score_get_best(const char *filepath)
{
    Score_t best;
    if (score_load_sorted(filepath, &best, 1) == 1) {
        return best.score;
    }
    return 0;
}

void score_print_table(const char *filepath, size_t top_n)
{
    if (top_n == 0 || top_n > SCORE_MAX_NUM) {
        top_n = SCORE_MAX_NUM;
    }

    Score_t scores[SCORE_MAX_NUM];
    size_t cnt = score_load_sorted(filepath, scores, top_n);

    printf("\n======================================================");
    printf("\n||                  TOP %zu REKORD                   ||", top_n);
    printf("\n======================================================");

    if (cnt == 0) {
        printf("  Nincs mentett pontszam.\n");
        printf("======================================================\n");
        return;
    }

    for (size_t i = 0; i < cnt; i++) {
        const char *row_color = "";
        const char *row_reset = "";

        if (i == 0) {
            row_color = "\033[1;33m";
            row_reset = "\033[0m";
        } else if (i == 1) {
            row_color = "\033[1;37m";
            row_reset = "\033[0m";
        } else if (i == 2) {
            row_color = "\033[33m";
            row_reset = "\033[0m";
        }

        printf("%s %3zu.   %-20s   %8d   %-16s%s", row_color, i + 1, scores[i].player_name, scores[i].score, scores[i].timestamp, row_reset);
    }

    printf("======================================================\n");
}