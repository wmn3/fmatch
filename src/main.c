#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <assert.h>
#include "sqlite3.h"
#include "db.h"
#include "match.h"
#include "utils.h"


const char *kHelp = "fumble master";
const char *kVersion = "-0.4.2";

void init(int argc, const char **argv) {
    if (argc < 3) {
        printf("fmatch::Error: shell name not provided");
        return;
    }
    char *config_path = expand_home(concat_strings("~/.config/fmatch/", argv[2]));
    EntryType entry_type = get_type(config_path);
    if (entry_type != EntryFile) {
        printf("echo 'fmatch::Error: configuration missing for shell'");
        return;
    }
    char *config = read_file(config_path);
    printf("%s", config);
    fflush(stdout);
    free(config);
    free(config_path);
}

const char *kBashZshConfig =
"f() {\n"
"    dir=\"$(fmatch match -d $@)\"\n"
"    if [[ \"$dir\" == \"fmatch: no match\" ]]; then\n"
"       echo \"$dir\"\n"
"    else\n"
"        cd $dir\n"
"    fi\n"
"    ls --almost-all --group-directories-first\n"
"}\n"
"fc() {\n"
"    dir=\"$(fmatch match -d -c $@)\"\n"
"    if [[ \"$dir\" == \"fmatch: no match\" ]]; then\n"
"        echo \"$dir\"\n"
"    else\n"
"        cd $dir\n"
"    fi\n"
"}\n"
"o() {\n"
"    dir=\"$(fmatch match -f -c $@)\"\n"
"    if [[ \"$dir\" == \"fmatch: no match\" ]]; then\n"
"       echo \"$dir\"\n"
"    else\n"
"        nvim $dir\n"
"    fi\n"
"}\n"
"fl() {\n"
"    dir=\"$(fmatch match -d -c $@)\"\n"
"    if [[ \"$dir\" == \"fmatch: no match\" ]]; then\n"
"       echo \"$dir\"\n"
"    else\n"
"        ls --almost-all --group-directories-first $dir\n"
"    fi\n"
"}\n";

void default_config() {
    const char *config_dir = expand_home("~/.config/fmatch");
    mkdirs(config_dir);
    char *file_path = concat_strings(config_dir, "/bash");
    overwrite_file(file_path, kBashZshConfig);
    free(file_path);
    file_path = concat_strings(config_dir, "/zsh");
    overwrite_file(file_path, kBashZshConfig);
    free(file_path);
}


int main(int argc, const char **argv) {
    if (argc == 1) {
        printf("No command provided");
        return 0;
    }

    if (strcmp(argv[1], "init") == 0) {
        init(argc, argv);
    } else if (strcmp(argv[1], "default") == 0) {
        default_config();
    } else if (strcmp(argv[1], "match") == 0) {
        match(argc, argv);
    } else if (strcmp(argv[1], "queries") == 0) {
        queries();
    } else if (strcmp(argv[1], "purge") == 0) {
        purge();
    } else if (strcmp(argv[1], "help") == 0 || strcmp(argv[1], "--help") == 0) {
        printf("%s", kHelp);
    } else if (strcmp(argv[1], "version") == 0 || strcmp(argv[1], "--version") == 0) {
        printf("fmatch version %s", kVersion);
    } else {
        printf("No such command");
    }
    return 0;
}
