#include <Python.h>
#include <filesystem>
#include <stdexcept>

int main(int argc, wchar_t* argv[])
{
    Py_SetProgramName(argv[0]);
    Py_Initialize();

    auto script = std::filesystem::path(argv[0]).parent_path() / "ui" / "main_window.py";
    FILE* f = _wfopen(script.c_str(), L"r");
    if (!f)
        throw std::runtime_error("Cannot open launcher UI script");

    int rc = PyRun_SimpleFileEx(f, script.string().c_str(), 1);
    Py_Finalize();
    return rc;
}
