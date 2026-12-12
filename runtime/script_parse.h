/* The --script / --script-file button script, kept apart from host_common.c so tools/scripttest.c can check it on its own. */
#ifndef SCRIPT_PARSE_H
#define SCRIPT_PARSE_H
#include <stdlib.h>
#include <string.h>

/* --script "frame:btn,frame:btn,..." : press btn for 6 frames starting at frame; "frame:btn*N" holds it N frames
   (N2O's menu wheel repeats a held direction every 2 frames, so 6 frames move it 3 places). A name with a "1" or "2"
   in front ("2x") is that player's button only; without, it is player 1's (and player 2's too with player2 = 2).
   btn: u d l r x o s t st se l1 r1 l2 r2. White space around the events (a file's final newline, a CRLF, spaces after a comma)
   is ignored; an unknown button name is skipped. */
static struct { unsigned frame; unsigned short mask; unsigned short hold; unsigned char player; } script[2048];   /* player: 0 = both, 1, 2 */ static int script_n;
void host_set_script(const char *t) {
    static const struct { const char *n; int bit; } names[] = {
        {"u",4},{"r",5},{"d",6},{"l",7},{"st",3},{"se",0},{"x",14},{"o",13},{"s",15},{"t",12},
        {"l1",10},{"r1",11},{"l2",8},{"r2",9},{0,0} };
    while (*t && script_n < 2048) {
        unsigned f = (unsigned)strtoul(t, (char **)&t, 10);   /* skips white space before a number */
        if (*t == ':') t++;
        while (*t == ' ' || *t == '\t') t++;
        char nm[8]; int k = 0;
        while (*t && *t != ',' && *t != '*' && (unsigned char)*t > ' ' && k < 7) nm[k++] = *t++;
        nm[k] = 0;
        unsigned hold = 6, player = 0;
        if ((nm[0] == '1' || nm[0] == '2') && nm[1]) { player = (unsigned)(nm[0] - '0'); memmove(nm, nm + 1, strlen(nm)); }
        if (*t == '*') { t++; hold = (unsigned)strtoul(t, (char **)&t, 10); if (hold < 1) hold = 1; if (hold > 65535) hold = 65535; }
        while (*t && *t != ',' && (unsigned char)*t <= ' ') t++;   /* white space after the name, the final newline */
        if (*t == ',') t++;
        for (int i = 0; names[i].n; i++) if (!strcmp(names[i].n, nm)) {
            script[script_n].frame = f; script[script_n].mask = (unsigned short)(1 << names[i].bit); script[script_n].hold = (unsigned short)hold; script[script_n].player = (unsigned char)player; script_n++;
        }
    }
}
#endif
