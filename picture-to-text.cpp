#include <iomanip>
#include <sstream>
#include <unistd.h>
#include <sys/wait.h>
#include <tesseract/baseapi.h>
#include <leptonica/allheaders.h>
#include <iostream>

std::string run_command_capture(const char* path) {
    int pipefd[2];
    if (pipe(pipefd) == -1) {
        perror("pipe failed");
        return "";
    }

    pid_t pid = fork();
    if (pid == 0) {
        close(pipefd[0]);
        dup2(pipefd[1], STDOUT_FILENO);
        dup2(pipefd[1], STDERR_FILENO);
        close(pipefd[1]);

        execl(path, path, (char*)nullptr);

        perror("execl failed");
        _exit(1);
    }

    close(pipefd[1]);

    std::string output;
    char buffer[256];
    ssize_t n;
    while ((n = read(pipefd[0], buffer, sizeof(buffer) - 1)) > 0) {
        buffer[n] = '\0';
        output += buffer;
    }
    close(pipefd[0]);

    waitpid(pid, nullptr, 0);

    while (!output.empty() && (output.back() == '\n' || output.back() == '\r')) {
        output.pop_back();
    }

    return output;
}

int main(int argc, char** argv)
{

    std::string area = run_command_capture("/bin/slurp");
    const char* scrnshot = "screenshot.png";

    pid_t pid = fork();
    if(pid == 0) {
        execl("/usr/bin/grim", "grim", "-g", area.c_str(), scrnshot, (char*)nullptr);

        perror("execl failed");
        _exit(1);
    }
    else if(pid > 0) {
        int status;
        waitpid(pid, &status, 0);
    }

    else {
        perror("fork failed");
    }

    tesseract::TessBaseAPI api;
    if (api.Init(nullptr, "eng")) {        // nullptr = use env var TESSDATA_PREFIX
        std::cerr << "Tesseract init failed\n";
        return 1;
    }

    Pix* img = pixRead(scrnshot);
    if (!img) {
        std::cerr << "Cannot open image\n";
        return 1;
    }

    api.SetImage(img);
    char* txt = api.GetUTF8Text();
    std::cout << "The text extracted from the image is: " << txt;

    api.End();
    delete [] txt;
    pixDestroy(&img);
    return 0;
}
