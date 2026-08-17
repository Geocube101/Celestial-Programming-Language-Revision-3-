#pragma once

#include <algorithm>
#include <map>
#include <stack>
#include <chrono>
#include <semaphore>
#include <thread>

#include "../../Headers/Linktime/BytecodeInstruction.h"
#include "MemoryManager.h"
#include "Operations.h"
#include "../../Headers/Utility/StandardUtil.h"
#include "../../Headers/Utility/Identifier.h"

class MyInterpreter;

class MyInterpreterThread
{
public:
	enum class MyThreadStatus : byte { NOT_STARTED, IN_PROGRESS, COMPLETED, ERRED, KILLED };
private:
	int ExitCode = -1;
	MyThreadStatus ThreadStatus = MyThreadStatus::NOT_STARTED;
	const byte* Bytecode;
	celestial_instruction_ptr_t Cursor = 0;
	size_t BytecodeLength;
	celestial_thread_id_t ThreadID;
	MyInterpreter* Interpreter;
	MyMemoryManager* MemoryManager;
	MyMemoryManagerThread MemoryThread;
	MyMemoryManager::MyStackFrame* GlobalFrame;
	MyOperandStack OperandStack;

	void BytecodeMSET();
	void BytecodeMALC();
	void BytecodeMFRE();

	void BytecodeVPSH();
	void BytecodeVSET();
	void BytecodeVPLL();
	void BytecodeVPOP();

	void BytecodeDPTR();
	void BytecodeARRG();
	void BytecodeARRS();

	void BytecodeCVIF();
	void BytecodeCVDF();
	void BytecodeCVQF();

	void BytecodeCVID();
	void BytecodeCVFD();
	void BytecodeCVQD();

	void BytecodeCVIQ();
	void BytecodeCVFQ();
	void BytecodeCVDQ();

	void BytecodeCVFI();
	void BytecodeCVDI();
	void BytecodeCVQI();

	void BytecodeCSFM();
	void BytecodeDSFM();

	template <typename T>
	T DecodeObject()
	{
		T object = *pointer_cast<T>(this->Bytecode + this->Cursor);
		this->Cursor += sizeof(T);
		return object;
	}

	MyInterpreterThread(celestial_thread_id_t thread_id, const MyInterpreterThread* parent);
public:
	MyInterpreterThread(celestial_thread_id_t thread_id, const byte* bytecode, size_t buffer_len, celestial_size_t frame_size_bits, MyInterpreter* interpreter, MyMemoryManager* memory_manager);

	void Kill();

	bool IsStarted() const;
	bool IsRunning() const;
	bool IsComplete() const;
	bool IsErred() const;
	bool IsKilled() const;
	bool IsStopped() const;

	MyThreadStatus GetStatus() const;

	int Run();

	int GetExitCode() const;

	celestial_thread_id_t GetThreadID() const;

	MyInterpreterThread ForkThread(celestial_thread_id_t thread_id) const;
};

class MyInterpreter
{
private:
	celestial_thread_id_t NextThreadID = 0;
	MyMemoryManager MemoryManager;
	const celestial_size_t FrameSizeBits;
	std::vector<std::binary_semaphore> Locks;
	std::vector<MyInterpreterThread> Threads;
public:
	MyInterpreter(const byte* bytecode, size_t buffer_len, celestial_size_t stack_size_bytes, celestial_size_t frame_size_bits);

	void CheckRemoveClosedThread(MyInterpreterThread* thread);

	void KillThread(celestial_thread_id_t thread);
	void StartThread(celestial_thread_id_t thread);

	int Interpret();

	MyInterpreterThread* CreateThread(celestial_thread_id_t parent_id, bool auto_start = true);
	MyInterpreterThread* GetThreadByID(celestial_thread_id_t thread_id);
};