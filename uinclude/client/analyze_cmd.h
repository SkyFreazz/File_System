#ifndef ANALYZECMDC_H
#define ANALYZECMDC_H

struct tab_files{
    int argc;
    char** argv;
};

int lsstar(char *filename, int channel, struct tab_files* tab);

void free_tab (struct tab_files* tab);

int analyze_cmd(char *line_cmd, int channel);

#endif