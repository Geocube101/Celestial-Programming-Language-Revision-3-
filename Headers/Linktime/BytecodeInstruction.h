#pragma once

#include "../Utility/StandardUtil.h"
#include "../Utility/Identifier.h"
#include "../Utility/Qualifiers.h"
#include "../Compiletime/Objects/ConstantObject.h"
#include "RoutingTable.h"

class MyStoredObject;
class MyObjectStorage;

enum class ConditionFlags : celestial_condition_flag_t
{
	ALWAYS = 0,
	EQUAL = 1,
	NOTEQUAL = 2,
	SIGNEDGREATERTHAN = 3,
	SIGNEDLESSTHAN = 4,
	SIGNEDGREATEREQUAL = 5,
	SIGNEDLESSEQUAL = 6,
	UNSIGNEDGREATER = 7,
	UNSIGNEDLESSEQUAL = 8,
	NEGATIVE = 9,
	POSITIVE = 10,
};

class MyBytecodeInstruction
{
protected:
	struct MyVariableInfo
	{
		celestial_identifier_t UniqueID;
		byte Size;
		celestial_stack_id StackFrameIndex;

		MyVariableInfo(const MyStoredObject* variable);
	};

	template <typename T>
		requires (sizeof(T) > 8) && (std::is_integral_v<T> || std::is_floating_point_v<T> || std::is_base_of_v<Integral, T>)
	static void EncodeObject(std::vector<byte>& bytecode, const T& object)
	{
		byte* ptr = pointer_cast<byte>(&object);
		for (size_t i = 0; i < sizeof(T); i++) bytecode.push_back(ptr[i]);
	}

	template <typename T>
		requires (sizeof(T) <= 8) && (std::is_integral_v<T> || std::is_floating_point_v<T> || std::is_base_of_v<Integral, T>)
	static void EncodeObject(std::vector<byte>& bytecode, T object)
	{
		byte* ptr = pointer_cast<byte>(&object);
		for (size_t i = 0; i < sizeof(T); i++) bytecode.push_back(ptr[i]);
	}

	static void EncodeObject(std::vector<byte>& bytecode, const CelestialIdentifier& identifier);
	static void EncodeObject(std::vector<byte>& bytecode, const std::string& string);
	static void EncodeObject(std::vector<byte>& bytecode, const std::wstring& string);
public:
	enum class Bytecode : byte {
		MSET,	// MSET <cond> <size> <dst> <value>		- Set memory at <dst> to <value>
		MALC,	// MALC <cond> <size>					- Allocate <size> bits of heap memory and push pointer onto operand stack
		MFRE,	// MFRE <cond>							- Free heap memory at pointer on top of operand stack

		VPSH,	// VPSH <cond> <size> <src>				- Push variable at <src> onto operand stack
		VSET,	// VSET <cond> <value>					- Push 128 bit constant onto operand stack
		VPLL,	// VPLL <cond> <size> <dst>				- Pull value off operand stack to variable at <dst>
		VPOP,	// VPOP <cond>							- Pops the last operand off the stack without storing

		DPTR,	// DPTR <cond> <size> <dst>				- Pull value of address off operand stack
		ARRG,	// PARG <cond> <size>					- Get index of array using last two operands (OFFSET - Integer >> ARRAY - Pointer)
		ARRS,	// PARG <cond> <size>					- Set index of array using last three operands (VALUE - Pointer >> OFFSET - Integer >> ARRAY - Pointer)

		CVIF,	// CVIF <cond> <size> <signed>			- Convert integer to float
		CVDF,	// CVDF <cond>							- Convert double to float
		CVQF,	// CVQF <cond>							- Convert quadruple to float

		CVID,	// CVIF <cond> <size> <signed>			- Convert integer to double
		CVFD,	// CVDF <cond>							- Convert float to double
		CVQD,	// CVQF <cond>							- Convert quadruple to double

		CVIQ,	// CVIF <cond> <size> <signed>			- Convert integer to quadruple
		CVFQ,	// CVDF <cond>							- Convert float to quadruple
		CVDQ,	// CVQF <cond>							- Convert double to quadruple

		CVFI,	// CVIF <cond> <size> <signed>			- Convert float to integer
		CVDI,	// CVDF <cond> <size> <signed>			- Convert double to integer
		CVQI,	// CVQF <cond> <size> <signed>			- Convert quadruple to integer

		CSFM,	// CSFM <cond> <size> <id>				- Create stack frame
		DSFM,	// DSFM <cond> <force_run_gc>			- Pop stack frame

		IADD,	// VADD <cond> <size>					- Integer add
		FADD,	// VADD <cond>							- Float add
		DADD,	// VADD <cond>							- Double add
		QADD,	// VADD <cond>							- Quadruple add
	};

	Bytecode Instruction;
	ConditionFlags Condition;
protected:
	MyBytecodeInstruction(Bytecode instruction, ConditionFlags condition);
public:
	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};

class InstructionVPSH : public MyBytecodeInstruction
{
private:
	MyVariableInfo Src;
	byte Size;
public:
	InstructionVPSH(ConditionFlags condition, const MyStoredObject* src, celestial_size_t size);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};
class InstructionVSET : public MyBytecodeInstruction
{
private:
	MyPrimitiveConstant Val;
public:
	InstructionVSET(ConditionFlags condition, const MyPrimitiveConstant& val);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};
class InstructionVPLL : public MyBytecodeInstruction
{
private:
	MyVariableInfo Dst;
	byte Size;
public:
	InstructionVPLL(ConditionFlags condition, const MyStoredObject* dst, celestial_size_t size);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};
class InstructionVPOP : public MyBytecodeInstruction
{
public:
	InstructionVPOP(ConditionFlags condition);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};

class InstructionMSET : public MyBytecodeInstruction
{
private:
	MyVariableInfo Dst;
	MyPrimitiveConstant Val;
	byte Size;
public:
	InstructionMSET(ConditionFlags condition, const MyStoredObject* dst, const MyPrimitiveConstant& val, byte size);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};

class InstructionCPTR : public MyBytecodeInstruction
{
private:
	MyVariableInfo Src;
public:
	InstructionCPTR(ConditionFlags condition, const MyStoredObject* src);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};
class InstructionDPTR : public MyBytecodeInstruction
{
private:
	MyVariableInfo Dst;
	byte Size;
public:
	InstructionDPTR(ConditionFlags condition, const MyStoredObject* dst, celestial_size_t size);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};
class InstructionARRG : public MyBytecodeInstruction
{
private:
	MyVariableInfo Dst;
	MyVariableInfo Src;
	MyVariableInfo Off;
	byte Size;
public:
	InstructionARRG(ConditionFlags condition, const MyStoredObject* dst, const MyStoredObject* src, const MyStoredObject* offset, celestial_size_t size);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};
class InstructionARRS : public MyBytecodeInstruction
{
private:
	MyVariableInfo Val;
	MyVariableInfo Src;
	MyVariableInfo Off;
	byte Size;
public:
	InstructionARRS(ConditionFlags condition, const MyStoredObject* value, const MyStoredObject* src, const MyStoredObject* offset, celestial_size_t size);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};

class InstructionCVIF : public MyBytecodeInstruction
{
private:
	byte Size;
	IntegerSignedness Signed;
public:
	InstructionCVIF(ConditionFlags condition, byte size, IntegerSignedness signedness);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};
class InstructionCVDF : public MyBytecodeInstruction
{
public:
	InstructionCVDF(ConditionFlags condition);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};
class InstructionCVQF : public MyBytecodeInstruction
{
public:
	InstructionCVQF(ConditionFlags condition);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};

class InstructionCVID : public MyBytecodeInstruction
{
private:
	byte Size;
	IntegerSignedness Signed;
public:
	InstructionCVID(ConditionFlags condition, byte size, IntegerSignedness signedness);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};
class InstructionCVFD : public MyBytecodeInstruction
{
public:
	InstructionCVFD(ConditionFlags condition);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};
class InstructionCVQD : public MyBytecodeInstruction
{
public:
	InstructionCVQD(ConditionFlags condition);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};

class InstructionCVIQ : public MyBytecodeInstruction
{
private:
	byte Size;
	IntegerSignedness Signed;
public:
	InstructionCVIQ(ConditionFlags condition, byte size, IntegerSignedness signedness);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};
class InstructionCVFQ : public MyBytecodeInstruction
{
public:
	InstructionCVFQ(ConditionFlags condition);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};
class InstructionCVDQ : public MyBytecodeInstruction
{
public:
	InstructionCVDQ(ConditionFlags condition);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};

class InstructionCVFI : public MyBytecodeInstruction
{
private:
	byte Size;
	IntegerSignedness Signed;
public:
	InstructionCVFI(ConditionFlags condition, byte size, IntegerSignedness signedness);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};
class InstructionCVDI : public MyBytecodeInstruction
{
private:
	byte Size;
	IntegerSignedness Signed;
public:
	InstructionCVDI(ConditionFlags condition, byte size, IntegerSignedness signedness);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};
class InstructionCVQI : public MyBytecodeInstruction
{
private:
	byte Size;
	IntegerSignedness Signed;
public:
	InstructionCVQI(ConditionFlags condition, byte size, IntegerSignedness signedness);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};

class InstructionCSFM : public MyBytecodeInstruction
{
private:
	celestial_stack_id StackFrame;
public:
	InstructionCSFM(ConditionFlags condition, celestial_stack_id stack_frame_index);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};
class InstructionDSFM : public MyBytecodeInstruction
{
private:
	bool ForceRunGarbageCollector;
public:
	InstructionDSFM(ConditionFlags condition, bool force_run_gc);

	virtual void Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing);
};

typedef std::vector<std::shared_ptr<MyBytecodeInstruction>> celestial_instruction_stack;