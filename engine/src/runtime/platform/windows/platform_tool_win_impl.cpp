// do@Redlive

#include "runtime/platform/platform_tool.h"

#include "runtime/resource/file/file_system.h"

#include <windows.h>
#include <commdlg.h>
#include <shobjidl.h>
#include <fstream>
#include <algorithm>
#include <cctype>
#include <mutex>

namespace dodoe {

#ifdef DO_PLATFORM_WINDOWS

    namespace fs = std::filesystem;

    namespace {

        String EscapeXml(String value) {
            auto replace_all = [](String& text, const String& from, const String& to) {
                size_t pos = 0;
                while ((pos = text.find(from, pos)) != String::npos) {
                    text.replace(pos, from.size(), to);
                    pos += to.size();
                }
            };

            replace_all(value, "&", "&amp;");
            replace_all(value, "\"", "&quot;");
            replace_all(value, "'", "&apos;");
            replace_all(value, "<", "&lt;");
            replace_all(value, ">", "&gt;");
            return value;
        }

        String MakeProjectRelativePath(const FsPath& base_dir, const FsPath& target_path) {
            std::error_code ec;
            const FsPath relative = fs::relative(target_path, base_dir, ec);
            return String((ec ? target_path.lexically_normal() : relative.lexically_normal()).generic_string().c_str());
        }

        FsPath FindCoreAssemblyPath() {
            const std::array candidates = {
                FileSystem::GetEngineRootPath() / "GreenCake.dll",
                FileSystem::GetEngineRootPath() / "engine" / "src" / "scriptcore" / "bin" / "Debug" / "net10.0" / "GreenCake.dll",
            };

            for (const auto& candidate : candidates) {
                if (fs::exists(candidate)) {
                    return candidate;
                }
            }

            return {};
        }

        bool CollectCSharpFiles(const FsPath& asset_directory, std::vector<FsPath>& out_files) {
            out_files.clear();
            if (!fs::exists(asset_directory) || !fs::is_directory(asset_directory)) {
                return false;
            }

            for (const auto& entry : fs::recursive_directory_iterator(asset_directory)) {
                if (!entry.is_regular_file()) {
                    continue;
                }

                String extension = entry.path().extension().string();
                std::transform(extension.begin(), extension.end(), extension.begin(),
                    [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
                if (extension == ".cs") {
                    out_files.push_back(entry.path().lexically_normal());
                }
            }

            std::sort(out_files.begin(), out_files.end());
            return true;
        }

        bool WriteGeneratedProjectFile(const FsPath& project_file,
            const std::vector<FsPath>& source_files,
            const FsPath& core_assembly_path,
            const String& assembly_name) {
            std::ofstream fout(project_file);
            if (!fout.is_open()) {
                return false;
            }

            const FsPath base_dir = project_file.parent_path();

            fout << "<Project Sdk=\"Microsoft.NET.Sdk\">\n\n";
            fout << "  <PropertyGroup>\n";
            fout << "    <TargetFramework>net10.0</TargetFramework>\n";
            fout << "    <ImplicitUsings>disable</ImplicitUsings>\n";
            fout << "    <Nullable>disable</Nullable>\n";
            fout << "    <AllowUnsafeBlocks>true</AllowUnsafeBlocks>\n";
            fout << "    <LangVersion>12.0</LangVersion>\n";
            fout << "    <EnableDefaultCompileItems>false</EnableDefaultCompileItems>\n";
            fout << "    <OutputType>Library</OutputType>\n";
            fout << "    <AssemblyName>" << EscapeXml(assembly_name) << "</AssemblyName>\n";
            fout << "    <OutputPath>./</OutputPath>\n";
            fout << "    <AppendTargetFrameworkToOutputPath>false</AppendTargetFrameworkToOutputPath>\n";
            fout << "    <AppendRuntimeIdentifierToOutputPath>false</AppendRuntimeIdentifierToOutputPath>\n";
            fout << "    <BaseIntermediateOutputPath>./obj/</BaseIntermediateOutputPath>\n";
            fout << "    <IntermediateOutputPath>./obj/</IntermediateOutputPath>\n";
            fout << "  </PropertyGroup>\n\n";
            fout << "  <ItemGroup>\n";
            fout << "    <Reference Include=\"GreenCake\">\n";
            fout << "      <HintPath>" << EscapeXml(MakeProjectRelativePath(base_dir, core_assembly_path)) << "</HintPath>\n";
            fout << "      <Private>false</Private>\n";
            fout << "    </Reference>\n";
            fout << "  </ItemGroup>\n\n";
            fout << "  <ItemGroup>\n";
            for (const auto& source_file : source_files) {
                fout << "    <Compile Include=\"" << EscapeXml(MakeProjectRelativePath(base_dir, source_file)) << "\" />\n";
            }
            fout << "  </ItemGroup>\n\n";
            fout << "</Project>\n";
            return true;
        }

        std::mutex g_build_output_mutex;
        std::mutex g_build_serialize_mutex;
        String g_last_build_output;

        std::wstring Utf8ToWide(const String& text) {
            if (text.empty()) {
                return {};
            }
            const int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
            if (size <= 0) {
                return {};
            }
            std::wstring wide(static_cast<size_t>(size), L'\0');
            MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), wide.data(), size);
            return wide;
        }

        String CodePageToUtf8(const std::string& raw, const UINT code_page, const DWORD flags) {
            if (raw.empty()) {
                return {};
            }
            const int wide_size = MultiByteToWideChar(code_page, flags, raw.data(), static_cast<int>(raw.size()), nullptr, 0);
            if (wide_size <= 0) {
                return {};
            }
            std::wstring wide(static_cast<size_t>(wide_size), L'\0');
            MultiByteToWideChar(code_page, flags, raw.data(), static_cast<int>(raw.size()), wide.data(), wide_size);
            const int utf8_size = WideCharToMultiByte(CP_UTF8, 0, wide.data(), wide_size, nullptr, 0, nullptr, nullptr);
            if (utf8_size <= 0) {
                return {};
            }
            std::string utf8(static_cast<size_t>(utf8_size), '\0');
            WideCharToMultiByte(CP_UTF8, 0, wide.data(), wide_size, utf8.data(), utf8_size, nullptr, nullptr);
            return String(utf8.data(), utf8.size());
        }

        String DecodeProcessOutput(const std::string& raw) {
            String utf8 = CodePageToUtf8(raw, CP_UTF8, MB_ERR_INVALID_CHARS);
            if (!utf8.empty() || raw.empty()) {
                return utf8;
            }
            utf8 = CodePageToUtf8(raw, CP_ACP, 0);
            if (!utf8.empty()) {
                return utf8;
            }
            return CodePageToUtf8(raw, CP_OEMCP, 0);
        }

        bool RunProcessAndWait(const String& command_line, const FsPath& working_directory,
                               String& out_output, const UInt32 timeout_ms) {
            out_output.clear();
            SECURITY_ATTRIBUTES security_attributes{};
            security_attributes.nLength = sizeof(security_attributes);
            security_attributes.bInheritHandle = TRUE;
            HANDLE read_pipe = nullptr;
            HANDLE write_pipe = nullptr;
            if (!CreatePipe(&read_pipe, &write_pipe, &security_attributes, 0)) {
                const DWORD err = GetLastError();
                out_output = String("Failed to create process output pipe (error ");
                out_output += std::to_string(err);
                out_output += ")";
                DO_ERROR("RunProcessAndWait: CreatePipe failed, error code: {}", err);
                return false;
            }
            SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0);

            STARTUPINFOW startup_info{};
            startup_info.cb = sizeof(startup_info);
            startup_info.dwFlags = STARTF_USESTDHANDLES;
            startup_info.hStdOutput = write_pipe;
            startup_info.hStdError = write_pipe;
            startup_info.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
            PROCESS_INFORMATION process_info{};

            std::wstring mutable_command = Utf8ToWide(command_line);
            const std::wstring working_dir_wide = Utf8ToWide(working_directory.generic_string().c_str());

            HANDLE job = CreateJobObjectW(nullptr, nullptr);
            if (job != nullptr) {
                JOBOBJECT_EXTENDED_LIMIT_INFORMATION limit_info{};
                limit_info.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
                SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limit_info, sizeof(limit_info));
            }

            const BOOL launched = CreateProcessW(
                nullptr,
                mutable_command.data(),
                nullptr,
                nullptr,
                TRUE,
                CREATE_NO_WINDOW | CREATE_SUSPENDED,
                nullptr,
                working_dir_wide.empty() ? nullptr : working_dir_wide.c_str(),
                &startup_info,
                &process_info);

            if (!launched) {
                const DWORD err = GetLastError();
                CloseHandle(write_pipe);
                CloseHandle(read_pipe);
                if (job != nullptr) CloseHandle(job);
                out_output = String("Failed to start process (error ");
                out_output += std::to_string(err);
                out_output += "): ";
                out_output += command_line;
                DO_ERROR("RunProcessAndWait: CreateProcessW failed for '{}', error code: {}", command_line, err);
                return false;
            }

            CloseHandle(write_pipe);
            if (job != nullptr) {
                AssignProcessToJobObject(job, process_info.hProcess);
            }
            ResumeThread(process_info.hThread);

            std::string captured;
            char buffer[4096];
            bool timed_out = false;
            const UInt64 start_tick = GetTickCount64();
            auto drain_pipe = [&]() {
                for (;;) {
                    DWORD available = 0;
                    if (!PeekNamedPipe(read_pipe, nullptr, 0, nullptr, &available, nullptr) || available == 0) {
                        break;
                    }
                    const DWORD chunk = available < static_cast<DWORD>(sizeof(buffer))
                        ? available : static_cast<DWORD>(sizeof(buffer));
                    DWORD bytes_read = 0;
                    if (!ReadFile(read_pipe, buffer, chunk, &bytes_read, nullptr) || bytes_read == 0) {
                        break;
                    }
                    captured.append(buffer, bytes_read);
                }
            };

            for (;;) {
                const DWORD wait_result = WaitForSingleObject(process_info.hProcess, 20);
                drain_pipe();
                if (wait_result == WAIT_OBJECT_0) {
                    drain_pipe();
                    break;
                }
                if (timeout_ms > 0 && GetTickCount64() - start_tick >= timeout_ms) {
                    timed_out = true;
                    if (job != nullptr) {
                        TerminateJobObject(job, 1);
                    } else {
                        TerminateProcess(process_info.hProcess, 1);
                    }
                    WaitForSingleObject(process_info.hProcess, 5000);
                    drain_pipe();
                    break;
                }
            }

            CloseHandle(read_pipe);
            if (job != nullptr) {
                CloseHandle(job);
            }

            DWORD exit_code = 1;
            GetExitCodeProcess(process_info.hProcess, &exit_code);
            CloseHandle(process_info.hThread);
            CloseHandle(process_info.hProcess);

            out_output = DecodeProcessOutput(captured);
            if (timed_out) {
                if (!out_output.empty() && out_output.back() != '\n') {
                    out_output += '\n';
                }
                out_output += String("Build timed out after ");
                out_output += std::to_string(timeout_ms);
                out_output += String(" ms.");
                DO_ERROR("RunProcessAndWait: '{}' timed out", command_line);
                return false;
            }
            if (exit_code != 0) {
                DO_ERROR("RunProcessAndWait: '{}' exited with code {}", command_line, exit_code);
                return false;
            }
            return true;
        }

        void SetBuildOutput(const String& output) {
            std::lock_guard<std::mutex> lock(g_build_output_mutex);
            g_last_build_output = output;
        }

    } // namespace

    String PlatformTool::OpenProjectFileDialog() {
        char file_buffer[MAX_PATH]{};
        const String initial_dir = FileSystem::GetEngineRootPathString();
        OPENFILENAMEA ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = nullptr;
        ofn.lpstrFile = file_buffer;
        ofn.nMaxFile = static_cast<DWORD>(std::size(file_buffer));
        ofn.lpstrFilter = "Dodoe Project (*.doproj)\0*.doproj\0All Files (*.*)\0*.*\0";
        ofn.nFilterIndex = 1;
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
        ofn.lpstrInitialDir = initial_dir.c_str();
        return GetOpenFileNameA(&ofn) ? String(file_buffer) : String();
    }

    String PlatformTool::OpenDirectoryDialog(const String& initial_directory) {
        const HRESULT init_result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        const bool should_uninitialize = SUCCEEDED(init_result);

        IFileOpenDialog* dialog = nullptr;
        const HRESULT create_result = CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(&dialog));
        if (FAILED(create_result) || !dialog) {
            if (should_uninitialize) {
                CoUninitialize();
            }
            return {};
        }

        DWORD options = 0;
        if (SUCCEEDED(dialog->GetOptions(&options))) {
            dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
        }

        if (!initial_directory.empty()) {
            IShellItem* folder = nullptr;
            const std::wstring initial_directory_wide = FsPath(initial_directory).wstring();
            if (SUCCEEDED(SHCreateItemFromParsingName(initial_directory_wide.c_str(), nullptr, IID_PPV_ARGS(&folder)))) {
                dialog->SetFolder(folder);
                folder->Release();
            }
        }

        String selected_path;
        if (SUCCEEDED(dialog->Show(nullptr))) {
            IShellItem* item = nullptr;
            if (SUCCEEDED(dialog->GetResult(&item)) && item) {
                PWSTR wide_path = nullptr;
                if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &wide_path)) && wide_path) {
                    selected_path = FsPath(wide_path).lexically_normal().generic_string();
                    CoTaskMemFree(wide_path);
                }
                item->Release();
            }
        }

        dialog->Release();
        if (should_uninitialize) {
            CoUninitialize();
        }
        return selected_path;
    }

    bool PlatformTool::BuildCSharpAssembly(const FsPath& asset_directory,
        const FsPath& output_directory,
        const String& assembly_name,
        String* out_output,
        const UInt32 timeout_ms) {
        std::lock_guard<std::mutex> serialize_lock(g_build_serialize_mutex);
        String output;
        auto finish = [&](const bool ok) {
            if (out_output != nullptr) {
                *out_output = output;
            }
            SetBuildOutput(output);
            return ok;
        };

        std::vector<FsPath> source_files;
        if (!CollectCSharpFiles(asset_directory, source_files)) {
            output = String("Asset directory does not exist: ") + String(asset_directory.generic_string());
            DO_ERROR("BuildCSharpAssembly: asset directory '{}' does not exist", asset_directory.string());
            return finish(false);
        }

        std::error_code ec;
        fs::create_directories(output_directory, ec);

        const FsPath core_assembly_path = FindCoreAssemblyPath();
        if (core_assembly_path.empty()) {
            output = String("GreenCake.dll not found (engine root: ") + String(FileSystem::GetEngineRootPathString()) + ")";
            DO_ERROR("BuildCSharpAssembly: GreenCake.dll not found (engine root: {})", FileSystem::GetEngineRootPathString());
            return finish(false);
        }

        const FsPath generated_project_path = fs::absolute(output_directory / (assembly_name + ".generated.csproj"));
        if (!WriteGeneratedProjectFile(generated_project_path, source_files, core_assembly_path, assembly_name)) {
            output = String("Failed to write project file: ") + String(generated_project_path.generic_string());
            DO_ERROR("BuildCSharpAssembly: failed to write project file '{}'", generated_project_path.string());
            return finish(false);
        }

        const String command(std::string("dotnet build \"") + generated_project_path.string()
            + "\" -c Debug --nologo -nodeReuse:false -p:UseSharedCompilation=false");
        const bool ok = RunProcessAndWait(command, output_directory, output, timeout_ms);
        return finish(ok);
    }

    String PlatformTool::LastBuildOutput() {
        std::lock_guard<std::mutex> lock(g_build_output_mutex);
        return g_last_build_output;
    }

#endif//DO_PLATFORM_WINDOWS

} // dodoe
