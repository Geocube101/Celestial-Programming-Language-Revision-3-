#include "Celestial Programming Language (Revision 3).h"

#include <chrono>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#include "Headers/Compiletime/Compiler.h"
#include "Headers/Runtime/Interpreter.h"
#include "Headers/Utility/ArgumentParser.h"
#include "Headers/Utility/StandardUtil.h"
#include "Headers/Utility/BigInteger.h"
#include "Headers/Runtime/MemoryManager.h"
#include "Headers/Linktime/BytecodeInstruction.h"
#include "Headers/Linktime/RoutingTable.h"

#include "Headers/Utility/Stream.h"

/// <summary>
/// Primary function executing compilation/interpretation of script
/// </summary>
/// <param name="filepath">The file to compile or interpret</param>
/// <param name="arguments">The command line arguments of the program</param>
/// <param name="result_out">The result message</param>
/// <returns></returns>
int Master(const std::filesystem::path& filepath, const CommandLineArguments& arguments, std::wstring& result_out)
{
	celestial_size_t stack_size, frame_size;
	size_t bytecode_length;
	std::vector<byte> bytecode;

	if (filepath.extension() == "bytec")
	{
		// Load bytecode file
		std::ifstream filereader(filepath, std::ios::binary);
		filereader.read(pointer_cast<char>(&stack_size), sizeof(stack_size));
		filereader.read(pointer_cast<char>(&frame_size), sizeof(frame_size));
		filereader.read(pointer_cast<char>(&bytecode_length), sizeof(bytecode_length));
		bytecode.reserve(bytecode_length);
		filereader.read(pointer_cast<char>(bytecode.data()), bytecode_length);
		std::cout << "\FILEINTERPRET\n";
	}
	else
	{
		// Compile cstl file
		MyCompiler compiler(filepath);
		MyRoutingTable routing_table;
		celestial_instruction_stack instructions;
		MyCompileError compile_result = compiler.Compile(instructions, &routing_table);
		int exit_code = compile_result.ExitCode();

		if (exit_code != 0)
		{
			compile_result.Print(std::wcerr);
			return exit_code;
		}

		else std::cout << "COMPILATION SUCCESSFULL\n";
		stack_size = routing_table.GetStackSize();
		frame_size = routing_table.Storage->GetAllScopeFrames().front().GetFrameVariableSize();
		for (const auto& instruction : instructions) instruction->Encode(bytecode, routing_table);
		bytecode_length = bytecode.size();

		if (!arguments.HasArgument("--interpret"))
		{
			std::filesystem::path output;
			if (arguments.HasArgument("--output")) output = arguments.GetArgument("--output")[0];
			else output = filepath;
			if (output.extension() != ".bytec") output.replace_extension(output.extension().string() + ".bytec");
			std::ofstream filewriter(output, std::ios::binary);
			filewriter.write(pointer_cast<char>(&stack_size), sizeof(stack_size));
			filewriter.write(pointer_cast<char>(&frame_size), sizeof(frame_size));
			filewriter.write(pointer_cast<char>(&bytecode_length), sizeof(bytecode_length));
			filewriter.write(pointer_cast<char>(bytecode.data()), bytecode_length);
			return 0;
		}
		else std::cout << "\nAUTOINTERPRET\n";
	}
	
	MyInterpreter interpreter(bytecode.data(), bytecode.size(), stack_size, frame_size);
	std::chrono::time_point t1 = std::chrono::high_resolution_clock::now();
	int result = interpreter.Interpret();
	std::chrono::time_point t2 = std::chrono::high_resolution_clock::now();
	std::chrono::duration delta = t2 - t1;
	std::cout << "EXIT-CODE: " << result << '\n' << "Execution Time: ";
	long long nanoseconds = delta.count();
	if (nanoseconds > 1e9) std::cout << nanoseconds / 1e9 << "s";
	else if (nanoseconds > 1e6) std::cout << nanoseconds / 1e6 << "ms";
	else if (nanoseconds > 1e3) std::cout << nanoseconds / 1e3 << "us";
	else std::cout << nanoseconds << "ns";
	std::cout << '\n';
	return result;
}

#ifdef _WIN32
#include "Windows.h"
#include "TlHelp32.h"

/// <summary>
/// Gets the current processes Parent process ID
/// </summary>
/// <returns>The Parent process ID</returns>
DWORD Getppid()
{
	HANDLE hSnapshot;
	PROCESSENTRY32 pe32;
	DWORD ppid = 0, pid = GetCurrentProcessId();
	hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

	__try
	{
		if (hSnapshot == INVALID_HANDLE_VALUE || hSnapshot == NULL) __leave;
		ZeroMemory(&pe32, sizeof(pe32));
		pe32.dwSize = sizeof(pe32);
		if (!Process32First(hSnapshot, &pe32)) __leave;

		do
		{
			if (pe32.th32ProcessID == pid)
			{
				ppid = pe32.th32ParentProcessID;
				break;
			}
		} while (Process32Next(hSnapshot, &pe32));

	}
	__finally
	{
		if (hSnapshot != INVALID_HANDLE_VALUE && hSnapshot != NULL) CloseHandle(hSnapshot);
	}
	return ppid;
}

/// <summary>
/// Process wrapper for compiling/interpreting celestial scripts
/// </summary>
/// <param name="filepath">The filepath to compile or interpret</param>
/// <param name="arguments">The command line arguments passed</param>
/// <returns>The exit code</returns>
int Subprocess(const std::filesystem::path& filepath, const CommandLineArguments& arguments)
{
	FreeConsole();
	AllocConsole();
	SetConsoleTitleW(L"Celestial Compiler and Interpreter");
	HANDLE hout = GetStdHandle(STD_OUTPUT_HANDLE);
	DWORD cmode;
	GetConsoleMode(hout, &cmode);
	cmode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
	cmode |= DISABLE_NEWLINE_AUTO_RETURN;
	UINT coutcp = GetConsoleOutputCP();
	SetConsoleOutputCP(65001);
	SetConsoleMode(hout, cmode);
	SetConsoleCP(CP_UTF8);
	CONSOLE_FONT_INFOEX font_info;
	font_info.cbSize = sizeof(font_info);
	font_info.dwFontSize = { 0, 16 };
	font_info.FontWeight = 100;
	font_info.FontFamily = TMPF_DEVICE | TMPF_TRUETYPE;
	wcscpy_s(font_info.FaceName, L"DejaVu Sans Mono");
	SetCurrentConsoleFontEx(hout, TRUE, &font_info);
	setlocale(LC_ALL, "en_US.utf8");

	std::wstring result_msg;
	int result = Master(filepath, arguments, result_msg);
	std::wcout << result_msg;
	
	getc(stdin);
	FreeConsole();
	AttachConsole(Getppid());

	return result;
}
#endif

/// <summary>
/// Main entry point into the program
/// </summary>
/// <param name="nargs">The number of command line arguments passed</param>
/// <param name="argv">The command line arguments passed</param>
/// <returns>The exit code</returns>
int main(int nargs, const char* argv[])
{
	std::vector<std::string> args(argv + 1, argv + nargs);
	ArgumentParser parser("Celestial Programming Language", L"Celestial language compiler and bytecode interpreter");
	parser.AddArgument("file", L"The file to compile or execute");
	parser.AddFlag("--interpret", L"Whether to skip writing a bytecode file and directly execute it", "-i");
	parser.AddOptionalArgument("--output", L"Specifies a new output file to write compiled bytecode to", 1, "", "-o");

	CommandLineArguments arguments;
	parser.Parse(&arguments, args);

	return Subprocess(arguments.GetArgument("file").front(), arguments);
}
