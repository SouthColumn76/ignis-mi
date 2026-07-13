#include <Python.h>
#include <filesystem>
#include <cstdio>
#include <cstring>

int wmain(int argc, wchar_t* argv[])
{
    Py_SetProgramName(argv[0]);
    Py_Initialize();

    auto script = std::filesystem::path(argv[0]).parent_path() / "ui" / "main_window.py";
    FILE* f = _wfopen(script.c_str(), L"r");
    if (!f) {
        const std::string msg = "Cannot open launcher UI script: " + script.string();
        PySys_WriteStderr("Fatal: %s\n", msg.c_str());
        Py_Finalize();
        return 1;
    }

    int rc = PyRun_SimpleFileEx(f, script.string().c_str(), 1);
    if (rc != 0)
        PySys_WriteStderr("Fatal: launcher script exited with error\n");

    Py_Finalize();
    return rc;
}
