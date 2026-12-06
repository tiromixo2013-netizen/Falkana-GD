#include "Gd22081ShaderSourceCapture.h"

#include <cassert>
#include <string>

using falkana::gd22081::CapturedShaderSource;
using falkana::gd22081::Gd22081ShaderSourceCapture;

int main() {
    Gd22081ShaderSourceCapture capture;
    const char* fragments[] = {"precision mediump float;\n", "void main(){}"};
    const int lengths[] = {25, -1};
    assert(capture.capture(7, 2, fragments, lengths));

    CapturedShaderSource saved;
    assert(capture.find(7, saved));
    assert(saved.fragments.size() == 2);
    assert(saved.fragments[0] == std::string(fragments[0], 25));
    assert(saved.fragments[1] == "void main(){}");
    assert(saved.byteCount == 25 + 13);

    const char* invalid[] = {nullptr};
    assert(!capture.capture(7, 1, invalid, nullptr));
    assert(capture.find(7, saved)); // failed update is non-destructive

    const char* empty[] = {""};
    const int emptyLength[] = {0};
    assert(capture.capture(8, 1, empty, emptyLength));
    assert(capture.find(8, saved) && saved.byteCount == 0);

    capture.erase(7);
    assert(!capture.find(7, saved));
    capture.clear();
    assert(!capture.find(8, saved));
}
