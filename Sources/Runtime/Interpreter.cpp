#include <string>
#include <format>

#include "../../Headers/Runtime/Interpreter.h"
#include "../../Headers/Linktime/BytecodeInstruction.h"
#include "../../Headers/Runtime/Exceptions.h"

/* MyInterpreter */
MyInterpreterThread::MyInterpreterThread(celestial_thread_id_t thread_id, const MyInterpreterThread* parent) : ThreadID(thread_id), Bytecode(parent->Bytecode), BytecodeLength(parent->BytecodeLength), Interpreter(parent->Interpreter), MemoryManager(parent->MemoryManager), MemoryThread(MyMemoryManagerThread::SpawnThreadFromParent(&parent->MemoryThread)), OperandStack(parent->OperandStack), GlobalFrame(parent->GlobalFrame) {}
MyInterpreterThread::MyInterpreterThread(celestial_thread_id_t thread_id, const byte* bytecode, size_t buffer_len, celestial_size_t frame_size_bits, MyInterpreter* interpreter, MyMemoryManager* memory_manager) : ThreadID(thread_id), Bytecode(bytecode), BytecodeLength(buffer_len), Interpreter(interpreter), MemoryManager(memory_manager), MemoryThread(memory_manager), OperandStack(this->MemoryManager, 64)
{
	this->GlobalFrame = this->MemoryThread.AppendStackFrame(1, frame_size_bits, 0);
}

void MyInterpreterThread::BytecodeMSET()
{
	// Sets bits at a variable address
	// MSET <cond> <size> <dst> <value>
	const byte size = this->Bytecode[this->Cursor++];
	const CelestialIdentifier dst(this->DecodeObject<celestial_identifier_t>());
	MyMemoryManager::MyMemoryBlock* block = this->MemoryThread.GetTargetMemoryBlock(dst);
	if (block == nullptr) throw std::runtime_error("Invalid access ID");
	block->SetBitsAt(dst.GetVariableID(), size, this->Bytecode + this->Cursor);
	this->Cursor += CELESTIAL_MAX_INTEGRAL_SIZE;

	#ifdef _DEBUG
	std::cout << std::format("MSET: SIZE={}, VALUE={}\n", size, block->GetBitsAs<uint64_t>(dst.GetVariableID(), size));
	#endif
}
void MyInterpreterThread::BytecodeMALC()
{
	// Allocate <size> bits of heap memory and push pointer onto operand stack
	// MALC <cond> <size>

	const byte size = this->Bytecode[this->Cursor++];
	MyMemoryManager::MyMemoryBlock& block = this->MemoryManager->HeapAlloc(size);
	MyOperand& operand = this->OperandStack.push();
	celestial_identifier_t address = static_cast<celestial_identifier_t>(operand.BlockID) | 0x8000000000000000;
	operand.SetBitsAs<celestial_identifier_t>(0, address);

	#ifdef _DEBUG
	std::cout << std::format("MALC: SIZE={}, ADDR={}\n", size, address);
	#endif
}
void MyInterpreterThread::BytecodeMFRE()
{
	// Free heap memory at pointer on top of operand stack
	// MFRE <cond>

	MyOperand& operand = this->OperandStack.top();
	celestial_memory_address_t offset = static_cast<celestial_memory_address_t>(operand.GetBytesAs<celestial_identifier_t>(0) & 0x7FFFFFFFFFFFFFFF);
	this->MemoryManager->HeapFree(offset);
	this->OperandStack.pop();

	#ifdef _DEBUG
	std::cout << std::format("MFRE: ADDR={}\n", offset);
	#endif
}

void MyInterpreterThread::BytecodeVPSH()
{
	// Pushes an operand onto the operand stack
	// VPSH <cond> <size> <src>
	
	const byte size = this->Bytecode[this->Cursor++];
	const CelestialIdentifier src(this->DecodeObject<celestial_identifier_t>());
	MyOperand& operand = this->OperandStack.push();
	MyMemoryManager::MyMemoryBlock* block = this->MemoryThread.GetTargetMemoryBlock(src);
	if (block == nullptr) throw std::runtime_error("Invalid access ID");
	this->MemoryThread.CopyBlock(block, src.GetVariableID(), size);
	this->MemoryThread.PasteBlock(&operand, 0, size);

	#ifdef _DEBUG
	std::cout << std::format("VPSH: SRC={}/{}, SIZE={}\n", src.GetStackID(), src.GetVariableID(), size);
	#endif
}
void MyInterpreterThread::BytecodeVSET()
{
	// Sets bits at a variable address
	// VSET <cond> <value>
	
	MyOperand& operand = this->OperandStack.push();
	operand.SetBytes(0, this->Bytecode + this->Cursor, CELESTIAL_MAX_INTEGRAL_SIZE);
	this->Cursor += CELESTIAL_MAX_INTEGRAL_SIZE;

	#ifdef _DEBUG
	std::cout << std::format("VSET: VALUE={}M-{}L\n", operand.GetBitsAs<uint64_t>(0), operand.GetBitsAs<uint64_t>(64));
	#endif
}
void MyInterpreterThread::BytecodeVPLL()
{
	// Pulls an operand off the operand stack
	// VPLL <cond> <size> <dst>
	
	const byte size = this->Bytecode[this->Cursor++];
	const CelestialIdentifier dst(this->DecodeObject<celestial_identifier_t>());
	MyOperand& operand = this->OperandStack.top();
	MyMemoryManager::MyMemoryBlock* block = this->MemoryThread.GetTargetMemoryBlock(dst);
	this->MemoryThread.CopyBlock(&operand, 0, size);
	this->MemoryThread.PasteBlock(block, dst.GetVariableID(), size);
	this->OperandStack.pop();

	#ifdef _DEBUG
	std::cout << std::format("VPLL: DST={}/{}, SIZE={}\n", dst.GetStackID(), dst.GetVariableID(), size);
	#endif
}
void MyInterpreterThread::BytecodeVPOP()
{
	// Pulls an operand off the operand stack without storing
	// VPOP <cond>

	this->OperandStack.pop();

	#ifdef _DEBUG
	std::cout << "VPOP\n";
	#endif
}

void MyInterpreterThread::BytecodeDPTR()
{
	// Gets the value at memory of a pointer, writing the result to another variable
	// DPTR <cond> <dst> <src> <size>
	/*
	const celestial_identifier_t dst_id = this->NextIdentifier();
	const celestial_address_t dst = this->MemoryManager.GetVariableAddressFromID(dst_id);
	const celestial_identifier_t src_id = this->NextIdentifier();
	const celestial_address_t src = this->MemoryManager.GetVariableAddressFromID(src_id);
	const celestial_size_t size = this->NextSize();
	celestial_address_t pointer;
	this->MemoryManager.GetBitsAs(src, pointer);
	this->MemoryManager.CopyBitsFromTo(dst, pointer, size);

	#ifdef _DEBUG
	std::cout << std::format("CPTR: DST={}/{}, SRC={}/{}, SIZE={}\n", dst_id, dst, src_id, src, size);
	#endif
	*/
}
void MyInterpreterThread::BytecodeARRG()
{
	// Gets the offset value at memory of a pointer, writing the result to another variable
	// ARRG <cond> <dst> <src> <offset> <size>
	/*
	const CelestialIdentifier& dst = this->NextAddress();
	const CelestialIdentifier& src = this->NextAddress();
	const CelestialIdentifier& off = this->NextAddress();
	const celestial_size_t size = this->NextSize();

	MyMemoryManager::MyMemoryBlock* dst_frame = this->MemoryManager.GetTargetMemoryBlock(dst);
	MyMemoryManager::MyMemoryBlock* src_frame = this->MemoryManager.GetTargetMemoryBlock(src);
	MyMemoryManager::MyMemoryBlock* off_frame = this->MemoryManager.GetTargetMemoryBlock(off);
	if (dst_frame == nullptr || src_frame == nullptr || off_frame == nullptr) throw std::runtime_error("Access out of bounds");

	celestial_variable_id offset;
	off_frame->GetBitsAs(off.GetVariableID(), offset);
	this->MemoryManager.CopyBlock(src_frame, src.GetVariableID() + offset * size, size);
	this->MemoryManager.PasteBlock(dst_frame, dst.GetVariableID(), size);

	#ifdef _DEBUG
	uint64_t value = 0;
	src_frame->GetBitsAs(src.GetVariableID() + offset * size, value, size);
	std::cout << std::format("AARG: DST={}/{}, SRC={}/{}, OFF={}/{}, SIZE={}, VALUE={}\n", dst.GetStackID(), dst.GetVariableID(), src.GetStackID(), src.GetVariableID(), off.GetStackID(), off.GetVariableID(), size, value);
	#endif*/
}
void MyInterpreterThread::BytecodeARRS()
{
	// Gets the offset value at memory of a pointer, writing the result to another variable
	// ARRS <cond> <value> <src> <offset> <size>
	/*
	const CelestialIdentifier& val = this->NextAddress();
	const CelestialIdentifier& src = this->NextAddress();
	const CelestialIdentifier& off = this->NextAddress();
	const celestial_size_t size = this->NextSize();
	
	MyMemoryManager::MyMemoryBlock* val_frame = this->MemoryManager.GetTargetMemoryBlock(val);
	MyMemoryManager::MyMemoryBlock* src_frame = this->MemoryManager.GetTargetMemoryBlock(src);
	MyMemoryManager::MyMemoryBlock* off_frame = this->MemoryManager.GetTargetMemoryBlock(off);
	if (val_frame == nullptr || src_frame == nullptr || off_frame == nullptr) throw std::runtime_error("Access out of bounds");

	celestial_variable_id offset;
	off_frame->GetBitsAs(off.GetVariableID(), offset);
	this->MemoryManager.CopyBlock(val_frame, val.GetVariableID(), size);
	this->MemoryManager.PasteBlock(src_frame, src.GetVariableID() + offset * size, size);

	#ifdef _DEBUG
	uint64_t value = 0;
	src_frame->GetBitsAs(src.GetVariableID() + offset * size, value, size);
	std::cout << std::format("AARS: VAL={}/{}, SRC={}/{}, OFF={}/{}, SIZE={}, VALUE={}\n", val.GetStackID(), val.GetVariableID(), src.GetStackID(), src.GetVariableID(), off.GetStackID(), off.GetVariableID(), size, value);
	#endif*/
}

void MyInterpreterThread::BytecodeCVIF()
{
	// Converts an integer to a float
	// CVIF <cond> <size> <signed>
	const byte size = this->Bytecode[this->Cursor++];
	const IntegerSignedness signedness = static_cast<IntegerSignedness>(this->Bytecode[this->Cursor++]);
	MyOperand& operand = this->OperandStack.top();
}
void MyInterpreterThread::BytecodeCVDF()
{

}
void MyInterpreterThread::BytecodeCVQF()
{

}

void MyInterpreterThread::BytecodeCVID()
{

}
void MyInterpreterThread::BytecodeCVFD()
{

}
void MyInterpreterThread::BytecodeCVQD()
{

}

void MyInterpreterThread::BytecodeCVIQ()
{

}
void MyInterpreterThread::BytecodeCVFQ()
{

}
void MyInterpreterThread::BytecodeCVDQ()
{

}

void MyInterpreterThread::BytecodeCVFI()
{

}
void MyInterpreterThread::BytecodeCVDI()
{

}
void MyInterpreterThread::BytecodeCVQI()
{

}

void MyInterpreterThread::BytecodeCSFM()
{
	// Creates a new stack frame on the stack
	// CSFM <cond> <size> <id>

	celestial_size_t size = this->DecodeObject<celestial_size_t>();
	celestial_stack_id id = this->DecodeObject<celestial_stack_id>();
	this->MemoryThread.AppendStackFrame(id, size, this->Cursor);
}
void MyInterpreterThread::BytecodeDSFM()
{
	// Creates a new stack frame on the stack
	// DSFM <cond> <force_run_gc>

	bool force_run_gc = static_cast<bool>(this->Bytecode[this->Cursor++]);
	this->MemoryThread.PopStackFrame(this->Cursor);
}

void MyInterpreterThread::Kill()
{
	this->ExitCode = -1;
}

bool MyInterpreterThread::IsStarted() const
{
	return this->ThreadStatus != MyThreadStatus::NOT_STARTED;
}
bool MyInterpreterThread::IsRunning() const
{
	return this->ThreadStatus == MyThreadStatus::IN_PROGRESS;
}
bool MyInterpreterThread::IsComplete() const
{
	return this->ThreadStatus == MyThreadStatus::COMPLETED;
}
bool MyInterpreterThread::IsErred() const
{
	return this->ThreadStatus == MyThreadStatus::ERRED;
}
bool MyInterpreterThread::IsKilled() const
{
	return this->ThreadStatus == MyThreadStatus::KILLED;
}
bool MyInterpreterThread::IsStopped() const
{
	switch (this->ThreadStatus)
	{
		case MyThreadStatus::COMPLETED:
		case MyThreadStatus::ERRED:
		case MyThreadStatus::KILLED:
			return true;
		default:
			return false;
	}
}

int MyInterpreterThread::Run()
{
	if (this->IsStarted()) throw std::runtime_error("Thread already running");
	else if (this->IsStopped()) throw std::runtime_error("Thread finished");
	this->ThreadStatus = MyThreadStatus::IN_PROGRESS;
	MyBytecodeInstruction::Bytecode instruction;

	try
	{
		while (this->Cursor < this->BytecodeLength && this->ThreadStatus == MyThreadStatus::IN_PROGRESS)
		{
			instruction = static_cast<MyBytecodeInstruction::Bytecode>(this->Bytecode[this->Cursor++]);
			ConditionFlags condition = static_cast<ConditionFlags>(this->Bytecode[this->Cursor++]);

			switch (instruction)
			{
				case MyBytecodeInstruction::Bytecode::MSET:
					this->BytecodeMSET();
					break;
				case MyBytecodeInstruction::Bytecode::MALC:
					this->BytecodeMALC();
					break;
				case MyBytecodeInstruction::Bytecode::MFRE:
					this->BytecodeMFRE();
					break;
				case MyBytecodeInstruction::Bytecode::VPSH:
					this->BytecodeVPSH();
					break;
				case MyBytecodeInstruction::Bytecode::VSET:
					this->BytecodeVSET();
					break;
				case MyBytecodeInstruction::Bytecode::VPLL:
					this->BytecodeVPLL();
					break;
				case MyBytecodeInstruction::Bytecode::VPOP:
					this->BytecodeVPOP();
					break;
				case MyBytecodeInstruction::Bytecode::DPTR:
					this->BytecodeDPTR();
					break;
				case MyBytecodeInstruction::Bytecode::ARRG:
					this->BytecodeARRG();
					break;
				case MyBytecodeInstruction::Bytecode::ARRS:
					this->BytecodeARRS();
					break;
				case MyBytecodeInstruction::Bytecode::CVIF:
					break;
				case MyBytecodeInstruction::Bytecode::CVDF:
					break;
				case MyBytecodeInstruction::Bytecode::CVQF:
					break;
				case MyBytecodeInstruction::Bytecode::CVID:
					break;
				case MyBytecodeInstruction::Bytecode::CVFD:
					break;
				case MyBytecodeInstruction::Bytecode::CVQD:
					break;
				case MyBytecodeInstruction::Bytecode::CVIQ:
					break;
				case MyBytecodeInstruction::Bytecode::CVFQ:
					break;
				case MyBytecodeInstruction::Bytecode::CVDQ:
					break;
				case MyBytecodeInstruction::Bytecode::CVFI:
					break;
				case MyBytecodeInstruction::Bytecode::CVDI:
					break;
				case MyBytecodeInstruction::Bytecode::CVQI:
					break;
				case MyBytecodeInstruction::Bytecode::CSFM:
					this->BytecodeCSFM();
					break;
				case MyBytecodeInstruction::Bytecode::DSFM:
					this->BytecodeDSFM();
					break;
				default:
					__assume(false);
					throw std::runtime_error(std::format("Invalid instruction - {:02X}", static_cast<byte>(instruction)));
			}
		}

		//this->MemoryManager.PopStackFrame(this->Cursor);
		this->ThreadStatus = MyThreadStatus::COMPLETED;
		this->ExitCode = 0;
		return 0;
	}
	catch (const std::exception& e)
	{
		this->ThreadStatus = MyThreadStatus::ERRED;
		this->ExitCode = 1;
		std::cerr << std::format("\033[38;2;255;0;0mFatal Error during Execution:\n\tInstruction: {:02X}\n\tAddress: {:08X}\n ... What:\n\t", static_cast<byte>(instruction), this->Cursor) << e.what() << "\033[0m\n";
		return 1;
	}
}

MyInterpreterThread::MyThreadStatus MyInterpreterThread::GetStatus() const
{
	return this->ThreadStatus;
}

celestial_thread_id_t MyInterpreterThread::GetThreadID() const
{
	return this->ThreadID;
}

MyInterpreterThread MyInterpreterThread::ForkThread(celestial_thread_id_t thread_id) const
{
	return { thread_id, this };
}

/* MyInterpreter */
MyInterpreter::MyInterpreter(const byte* bytecode, size_t buffer_len, celestial_size_t stack_size_bytes, celestial_size_t frame_size_bits) : MemoryManager(stack_size_bytes), FrameSizeBits(frame_size_bits)
{
	this->Threads.emplace_back(0, bytecode, buffer_len, frame_size_bits, this, &this->MemoryManager);
	++this->NextThreadID;
}

void MyInterpreter::CheckRemoveClosedThread(MyInterpreterThread* thread)
{
	if (thread == nullptr || thread->IsRunning()) return;
	std::vector<MyInterpreterThread>::iterator&& iter = this->Threads.begin();
	const std::vector<MyInterpreterThread>::iterator end = this->Threads.end();

	for (iter; iter < end; ++iter)
	{
		if (&*iter == thread)
		{
			this->Threads.erase(iter);
			break;
		}
	}
}

int MyInterpreter::Interpret()
{
	int exit_code = this->Threads.at(0).Run();
	bool thread_active = this->Threads.size() > 1;

	while (thread_active)
	{
		std::this_thread::sleep_for(std::chrono::nanoseconds(100));
		thread_active = false;

		for (const MyInterpreterThread& thread : this->Threads)
		{
			if (thread.IsStopped()) continue;
			thread_active = true;
		}
	}

	return exit_code;
}

MyInterpreterThread* MyInterpreter::CreateThread(celestial_thread_id_t parent_id, bool auto_start)
{
	MyInterpreterThread* parent = this->GetThreadByID(parent_id);
	if (parent == nullptr || !parent->IsRunning()) throw std::runtime_error("Parent thread does not exist");
	parent_id = ++this->NextThreadID;
	MyInterpreterThread* thread = &(this->Threads.emplace_back(parent->ForkThread(parent_id)));
	if (!auto_start) return thread;
	std::thread worker([thread]() { return thread->Run(); });
	return thread;
}

MyInterpreterThread* MyInterpreter::GetThreadByID(celestial_thread_id_t thread_id)
{
	return &this->Threads.at(thread_id);
}