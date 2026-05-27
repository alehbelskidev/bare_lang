#include <stdio.h>

#include "lexer/lexer.h"

int main(void)
{
    FILE* f = fopen("abvim/editor_config.bare", "r");
    if (!f) {
        perror("File opening failed");
        return 1;
    }

    TokenList token_list = lexify_file_content(f);

    fclose(f);
    return 0;
}
