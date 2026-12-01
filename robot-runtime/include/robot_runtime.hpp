#include <optional>     // std::nullopt, std::optional<>
#include <string>     

using namespace std;

void run();
bool waitForInput ();
void processInput ();
void update ();
ssize_t readInput (int fd, string& buffer);
optional<string> extractMessage (string& buffer);
