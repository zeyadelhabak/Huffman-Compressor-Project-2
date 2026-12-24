#include "huffman.h"

// 8. Both the menu and the GUI use process().
static int menu(void)
{
    char answer[16], name[PATH_SIZE], folder[PATH_SIZE];
#include "huffman.h"

// 8. Both the menu and the GUI use process().
static int menu(void)
{
    char answer[16], name[PATH_SIZE], folder[PATH_SIZE];
    puts("1. Preview sample\n2. Compress\n3. Recursive compression\n4. Decompress\n5. Exit");
    printf("Choice [1]: ");
    if (!fgets(answer, sizeof(answer), stdin) || answer[0] == '1' || answer[0] == '\n') {
        if (!readFile("Sample.txt")) {
            free(data);
            const char sample[] = "ABCDEABCDABCABA";
            size = sizeof(sample) - 1;
            data = malloc(size);
            if (!data)
                return 0;
            memcpy(data, sample, size);
        }
        preview();
        return 1;
    }
    if (answer[0] == '5')
        return 1;
    if (answer[0] < '2' || answer[0] > '4')
        return 0;
    puts("Input file path (without quotes):");
    if (!fgets(name, sizeof(name), stdin))
        return 0;
    name[strcspn(name, "\r\n")] = '\0';
    if (answer[0] == '4') {
        puts("Existing output folder:");
        if (!fgets(folder, sizeof(folder), stdin))
            return 0;
        folder[strcspn(folder, "\r\n")] = '\0';
        return process('d', name, folder, 0);
    }
    int limit = answer[0] == '3' ? MAX_ROUNDS : 1;
    return process('c', name, NULL, limit);
}

static int command(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "--help")) {
        puts("Application.exe -c file [-o folder] [--recursive] [-b bytes]");
        puts("Application.exe -d file.com [-o folder]");
        puts("Application.exe --preview file");
        return 1;
    }
    if (argc == 3 && !strcmp(argv[1], "--preview") && readFile(argv[2])) {
        preview();
        return 1;
    }
    if (argc < 3 || (strcmp(argv[1], "-c") && strcmp(argv[1], "-d")))
        return 0;

    char mode = argv[1][1];
    const char *folder = NULL;
    int limit = 1;
    for (int i = 3; i < argc; i++) {
        if (!strcmp(argv[i], "-o") && i + 1 < argc)
            folder = argv[++i];
        else if (mode == 'c' && !strcmp(argv[i], "--recursive"))
            limit = MAX_ROUNDS;
        else if (mode == 'c' && !strcmp(argv[i], "-b") && i + 1 < argc) {
            char *text = argv[++i], *end;
            unsigned long value = strtoul(text, &end, 10);
            if (*text < '0' || *text > '9' || *end || value == 0 || value > LIMIT)
                return 0;
            chunk = (unsigned)value;
        }
        else
            return 0;
    }
    return process(mode, argv[2], folder, limit);
}

int main(int argc, char **argv)
{
    int ok;
    if (argc == 1)
        ok = menu();
    else
        ok = command(argc, argv);

    free(data);
    if (ok)
        return 0;
    puts("Check the input, the matching .cod and the 64 MiB limit.");
    puts("Use an empty output folder. Existing files are protected.");
    return 1;
}
