#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

const char *COLOR_PATTERN = "roygbv";

enum PATTERN {
    R,
    O,
    Y,
    G,
    B,
    V,
    PATTERN_LENGTH,
};
int findPatternIndex(char input) {
    switch (input) {
        case 'r': return R;
        case 'o': return O;
        case 'y': return Y;
        case 'g': return G;
        case 'b': return B;
        case 'v': return V;
        default:
            fprintf(stderr, "Unknown Char for findIndex: %c | 0x%X\n", input, (int)input);
            return -1;
    }
}

int calculateDistance(int start, int end) {
    int d = end - start;
    if (d <= 0) d += PATTERN_LENGTH;
    if (d < 0) {
        fprintf(stderr, "distance calc error: start=%d end=%d distance_calculated=%d", start, end, d);
        exit(-1);
    }

    return d;
}

int calculateDistanceChars(char start, char end) {
    int endInd = findPatternIndex(end);
    int startInd = findPatternIndex(start);

    if (endInd < 0 || startInd < 0) {
        fprintf(stderr, "index calc error: start=%d end=%d", startInd, endInd);
        exit(-1);
    }

    return calculateDistance(startInd, endInd);
}

int findFarthestCharAvailable(int currentChar, int *counts) {
    for (int d = 5; d > 0; d--) {
        int targetChar = (currentChar + d) % PATTERN_LENGTH;
        if (counts[targetChar] > 0) return targetChar;
    }
    return -1;
}

int calculateMaxRearrangedDistance(int *counts) {
    int currentChar = R;
    int distance = 0;

    // all R's basically max distance
    distance += counts[currentChar] * PATTERN_LENGTH;

    // yes i am modifying parameters everything is a pointer fuxck you
    counts[currentChar] = 0;

    while (1) {
        int nextChar = findFarthestCharAvailable(currentChar, counts);
        if (nextChar < 0) break;

        // distance from prev to next color:
        distance += calculateDistance(currentChar, nextChar);

        // all remaining of the next color -> all max distance:
        distance += (counts[nextChar] - 1) * PATTERN_LENGTH;
        counts[nextChar] = 0;
        currentChar = nextChar;
    }
    return distance;
}

int main(int argc, char **argv) {
    printf("aboba, %d: %s | %s\n", argc, argv[0], COLOR_PATTERN);

    FILE *input = fopen("./input.txt", "r");
    if (!input) {
        fprintf(stderr, "File cannot be opened\n.");
        return 1;
    }

    int counts[] = {0, 0, 0, 0, 0, 0};
    int totalDistance = 0;
    char currentChar = 'r';
    int nextChar = fgetc(input);
    while (nextChar != EOF) {
        if ((char)nextChar != '\n') { // why tf are there newlines in the input
            counts[findPatternIndex((char)nextChar)]++;
            int d = calculateDistanceChars(currentChar, (char)nextChar);
            totalDistance += d;
            currentChar = (char)nextChar;
        }
        nextChar = fgetc(input);
    }

    int res2 = calculateMaxRearrangedDistance(counts);

    printf("Counts: %d %d %d %d %d %d\n", counts[0], counts[1], counts[2], counts[3], counts[4], counts[5]);
    printf("Answer 1:\tTotal distance: %d\n", totalDistance);
    printf("Answer 2:\tMax rearranged distance: %d\n", res2);
    return 0;
}
