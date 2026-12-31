/* The Night Road: who says what, and how it ends. By number in the cast (pack.py). The user has the last word on every line. */
typedef struct { uint8_t place, night, from, clip, t; int16_t x, z, yaw; int8_t who; uint8_t wfrom, wclip, wt; int16_t wx, wz, wyaw; int16_t tx, tz, d, h, cyaw, feet; const char *say; } Shot;      /* from: 0 a clip of all, 1 stance, 2 winner, 3 entry, 4 the walk of a fight; t: the step at which it stands, 255 it moves; cm and degrees; who: a second figure, by number in the cast, -1 none */
typedef struct { uint8_t no, rival, home; const char *rivals, *door; Shot shot[2]; } Story;
#define ALONE -1, 0, 0, 0, 0, 0, 0
static const Story STORY[] = {
    { 0, 1, 3, "You again. Good.", "Give an old man ten more years.", {
        { 4, 0, 0, C_SIT, 255, 0, 0, 205, ALONE, 0, 0, 360, 115, 10, 84, "He got ten years, and complained on every single day of them." },
        { 0, 0, 0, C_STAND, 255, 0, 0, 180, ALONE, 0, 0, 400, 118, 8, 106, "The key to the gym now hangs round Brack's neck." } } },
    { 1, 0, 13, "Do not blink this time.", "Did my teacher win?", {
        { 13, 1, 0, C_STAND, 255, 0, 0, 195, ALONE, 0, 0, 420, 110, -8, 98, "She had won. She had asked for a quiet life." },
        { 9, 0, 0, C_STAND, 255, 30, 0, 20, ALONE, 0, 0, 480, 140, -10, 92, "Ilve found the house by the sea and did not ring the bell at once." } } },
    { 2, 5, 2, "You cannot steer around me.", "Give my lake its winter back.", {
        { 2, 1, 0, C_KNEEL, 49, 0, 0, 150, ALONE, 0, 0, 430, 80, 10, 104, "The lake is frozen again." },
        { 2, 0, 0, C_STROLL, 255, 40, 0, 0, 0, 0, C_STROLL, 255, -40, -30, 0, 0, 0, 480, 140, 150, 98, "This winter everybody in the village has work." } } },
    { 3, 4, 10, "Show me something I have not seen.", "Beat me properly, if you can.", {
        { 10, 1, 0, C_SIT, 255, 0, 0, 205, ALONE, 5, 0, 400, 120, -15, 92, "He asked for one opponent who could beat him." },
        { 10, 0, 0, C_STAND, 255, 0, 0, 180, ALONE, 0, 0, 400, 60, 6, 104, "A small girl looks up at him and says she will need ten years." } } },
    { 4, 3, 6, "You fight like an old wave.", "Tell me where the pearl lies.", {
        { 6, 1, 0, C_STAND, 255, 45, 0, -25, ALONE, 0, 0, 500, 150, -8, 92, "He asked where the greatest pearl of all lies." },
        { 1, 0, 2, 0, 255, 0, 0, 180, ALONE, 0, 0, 500, 100, -12, 98, "It was still growing, so he left it there." } } },
    { 5, 2, 12, "I still have families to pay.", "I want one boat back.", {
        { 12, 1, 0, C_STAND, 255, 25, 0, 20, ALONE, 0, 0, 480, 140, 10, 98, "The river gave the boat back." },
        { 12, 0, 0, C_STAND, 255, 55, 0, 240, 4, 0, C_STAND, 255, -45, 20, 120, 0, 0, 490, 130, 0, 92, "She still takes the families across for nothing." } } },
    { 7, 9, 10, "Tonight they came to see me.", "Give me one more full house.", {
        { 10, 0, 2, 0, 255, 0, 0, 180, ALONE, 0, 0, 480, 110, 8, 92, "Every chair was taken. He counted them twice." },
        { 10, 1, 0, C_SIT, 255, 0, 0, 160, ALONE, -5, 0, 400, 120, 12, 98, "It was the best night of the whole tour." } } },
    { 9, 7, 8, "I do not move. You will.", "Let the hill lie still.", {
        { 8, 1, 0, C_STAND, 255, 30, 0, 25, ALONE, 0, 0, 500, 150, 8, 92, "In spring he waited for the noise. It did not come." },
        { 8, 0, 0, C_LAND_BACK, 254, 0, 0, 90, ALONE, 0, 0, 400, 130, 14, 98, "Then he slept for three days." } } },
    { 11, 12, 7, "You heard nothing. Good.", "You know my real name.", {
        { 7, 1, 0, C_STAND, 255, 30, 0, 25, ALONE, 0, 0, 480, 140, -10, 92, "He told her the name. She did not repeat it to anybody." },
        { 12, 0, 0, C_STAND, 255, 0, 0, 180, ALONE, 0, 0, 420, 90, 8, 98, "The woman at the door knew it already." } } },
    { 12, 11, 15, "I can smell you in the smoke.", "Leave the woods alone.", {
        { 15, 0, 1, 0, 255, 0, 0, 205, ALONE, 0, 0, 430, 100, 10, 92, "Nobody could find the road to the forest any more." },
        { 15, 1, 0, C_SIT, 255, 0, 0, 200, ALONE, 0, 0, 400, 120, -12, 98, "On Sundays she still comes down for soup." } } },
    { 8, 14, 4, "Step back. It still takes aim.", "I want one day of peace.", {
        { 4, 1, 0, C_SIT, 255, 0, 0, 205, ALONE, -5, 0, 400, 120, 12, 98, "For one day the arm was only iron." },
        { 11, 0, 0, C_KNEEL, 49, 0, 0, 150, ALONE, 0, 0, 430, 80, 10, 104, "Then she taught it to plant trees." } } },
    { 10, 6, 11, "You stand like somebody else.", "Show me the last movement.", {
        { 13, 0, 1, 0, 255, 0, 0, 205, ALONE, 0, 0, 470, 110, 10, 96, "Voss showed it to her. Her teacher had simply bowed." },
        { 11, 0, 2, 0, 255, 0, 0, 180, ALONE, 0, 0, 480, 110, -8, 96, "Now two small children come to her every morning." } } },
    { 14, 8, 5, "The desert has time. Have you?", "I ask for water. Nothing else.", {
        { 1, 0, 0, C_KNEEL, 49, 0, 0, 150, ALONE, 0, 0, 450, 90, 10, 104, "On the third morning the rope was wet." },
        { 5, 0, 0, C_STAND, 255, 50, 0, 235, 8, 0, C_STAND, 255, -45, 20, 125, 0, 0, 580, 150, 0, 92, "Everybody could drink. He asked nobody where they came from." } } },
    { 6, 10, 0, "You count your steps. I hear mine.", "One dance with my brother.", {
        { 0, 1, 2, 0, 255, 0, 0, 180, ALONE, 0, 0, 480, 110, 8, 96, "He came, and it lasted for one song." },
        { 12, 0, 1, 0, 255, 0, 0, 205, ALONE, 0, 0, 470, 100, -8, 96, "The next song she danced alone, and she danced it well." } } },
    { 13, 3, 8, "I was the best. Ask anybody. All dead.", "Fill my jar once more.", {
        { 8, 1, 0, C_SIT, 255, 0, 0, 205, ALONE, -5, 0, 390, 100, 12, 98, "The jar was full to the brim. It was plum juice." },
        { 8, 0, 2, 0, 255, 0, 0, 180, ALONE, 0, 0, 440, 95, -8, 96, "It had always been plum juice. She had never told him." } } },
    { 15, 10, 14, "I have seen you before. Everybody.", "One night of sleep.", {
        { 9, 1, 0, C_SIT, 255, 0, 0, 205, ALONE, -5, 0, 430, 130, 12, 98, "He asked for one night of sleep." },
        { 9, 0, 0, C_LAND_BACK, 254, 0, 0, 90, ALONE, 0, 0, 420, 130, 14, 98, "Nobody opened the door that evening." } } },
};
