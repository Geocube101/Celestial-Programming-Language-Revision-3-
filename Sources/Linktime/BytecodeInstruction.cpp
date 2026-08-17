#include "../../Headers/Linktime/BytecodeInstruction.h"

#include "../../Headers/Compiletime/Storage/ObjectStorage.h"
#include "../../Headers/Compiletime/Storage/StoredObject.h"

/* MyVariableInfo */

MyBytecodeInstruction::MyVariableInfo::MyVariableInfo(const MyStoredObject* variable) : UniqueID(variable->GetUniqueVariableID()), Size(variable->GetType().GetSize()), StackFrameIndex((variable->IsCached()) ? 0xFFFF : variable->GetLayerScope().StackFrameIndex) {}

/* MyBytecodeInstruction */
void MyBytecodeInstruction::EncodeObject(std::vector<byte>& bytecode, const CelestialIdentifier& identifier)
{
	return MyBytecodeInstruction::EncodeObject(bytecode, static_cast<uint64_t>(identifier));
}
void MyBytecodeInstruction::EncodeObject(std::vector<byte>& bytecode, const std::string& string)
{
	for (char c : string) bytecode.push_back(static_cast<byte>(c));
	bytecode.push_back(0);
}
void MyBytecodeInstruction::EncodeObject(std::vector<byte>& bytecode, const std::wstring& string)
{
	for (wchar_t c : string) MyBytecodeInstruction::EncodeObject(bytecode, c);
	bytecode.push_back(0);
}

MyBytecodeInstruction::MyBytecodeInstruction(Bytecode instruction, ConditionFlags condition) : Instruction(instruction), Condition(condition) {}

void MyBytecodeInstruction::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	bytecode.push_back(static_cast<byte>(this->Instruction));
	bytecode.push_back(static_cast<byte>(this->Condition));
}

/* VPSH */
InstructionVPSH::InstructionVPSH(ConditionFlags condition, const MyStoredObject* src, celestial_size_t size) : MyBytecodeInstruction(Bytecode::VPSH, condition), Src(src), Size(size) {}

void InstructionVPSH::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
	bytecode.push_back(static_cast<byte>(this->Size));
	MyBytecodeInstruction::EncodeObject(bytecode, routing.GetLocalVariableAddress(this->Src.StackFrameIndex, this->Src.UniqueID));
}

/* VSET */
InstructionVSET::InstructionVSET(ConditionFlags condition, const MyPrimitiveConstant& val) : MyBytecodeInstruction(Bytecode::VSET, condition), Val(val) {}

void InstructionVSET::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
	this->Val.GetBytes(bytecode);
}

/* VPLL */
InstructionVPLL::InstructionVPLL(ConditionFlags condition, const MyStoredObject* dst, celestial_size_t size) : MyBytecodeInstruction(Bytecode::VPLL, condition), Dst(dst), Size(size) {}

void InstructionVPLL::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
	bytecode.push_back(static_cast<byte>(this->Size));
	MyBytecodeInstruction::EncodeObject(bytecode, routing.GetLocalVariableAddress(this->Dst.StackFrameIndex, this->Dst.UniqueID));
}

/* VPOP */
InstructionVPOP::InstructionVPOP(ConditionFlags condition) : MyBytecodeInstruction(Bytecode::VPOP, condition) {}

void InstructionVPOP::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
}

/* MSET */
InstructionMSET::InstructionMSET(ConditionFlags condition, const MyStoredObject* dst, const MyPrimitiveConstant& val, byte size) : MyBytecodeInstruction(Bytecode::MSET, condition), Dst(dst), Val(val), Size(size) {}

void InstructionMSET::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
	bytecode.push_back(static_cast<byte>(this->Size));
	MyBytecodeInstruction::EncodeObject(bytecode, routing.GetLocalVariableAddress(this->Dst.StackFrameIndex, this->Dst.UniqueID));
	this->Val.GetBytes(bytecode);
}

/* CPTR */
InstructionCPTR::InstructionCPTR(ConditionFlags condition, const MyStoredObject* src) : MyBytecodeInstruction(Bytecode::VSET, condition), Src(src) {}

void InstructionCPTR::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	const CelestialIdentifier& address = routing.GetLocalVariableAddress(this->Src.StackFrameIndex, this->Src.UniqueID);
	MyBytecodeInstruction::Encode(bytecode, routing);
	MyBytecodeInstruction::EncodeObject(bytecode, 0ULL);
	MyBytecodeInstruction::EncodeObject(bytecode, address);
}

/* DPTR */
InstructionDPTR::InstructionDPTR(ConditionFlags condition, const MyStoredObject* dst, celestial_size_t size) : MyBytecodeInstruction(Bytecode::VPLL, condition), Dst(dst), Size(size) {}

void InstructionDPTR::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
	MyBytecodeInstruction::EncodeObject(bytecode, this->Size);
	MyBytecodeInstruction::EncodeObject(bytecode, routing.GetLocalVariableAddress(this->Dst.StackFrameIndex, this->Dst.UniqueID));
}

/* ARRG */
InstructionARRG::InstructionARRG(ConditionFlags condition, const MyStoredObject* dst, const MyStoredObject* src, const MyStoredObject* offset, celestial_size_t size) : MyBytecodeInstruction(Bytecode::ARRG, condition), Dst(dst), Src(src), Off(offset), Size(size) {}

void InstructionARRG::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	//MyBytecodeInstruction::Encode(bytecode, routing);
	//MyBytecodeInstruction::EncodeObject(bytecode, routing.GetLocalVariableAddress(this->Dst.StackFrameIndex, this->Dst.UniqueID));
	//MyBytecodeInstruction::EncodeObject(bytecode, routing.GetLocalVariableAddress(this->Src.StackFrameIndex, this->Src.UniqueID));
	//MyBytecodeInstruction::EncodeObject(bytecode, routing.GetLocalVariableAddress(this->Off.StackFrameIndex, this->Off.UniqueID));
	//MyBytecodeInstruction::EncodeObject(bytecode, this->Size);
}

/* ARRS */
InstructionARRS::InstructionARRS(ConditionFlags condition, const MyStoredObject* value, const MyStoredObject* src, const MyStoredObject* offset, celestial_size_t size) : MyBytecodeInstruction(Bytecode::ARRS, condition), Val(value), Src(src), Off(offset), Size(size) {}

void InstructionARRS::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	//MyBytecodeInstruction::Encode(bytecode, routing);
	//MyBytecodeInstruction::EncodeObject(bytecode, routing.GetLocalVariableAddress(this->Val.StackFrameIndex, this->Val.UniqueID));
	//MyBytecodeInstruction::EncodeObject(bytecode, routing.GetLocalVariableAddress(this->Src.StackFrameIndex, this->Src.UniqueID));
	//MyBytecodeInstruction::EncodeObject(bytecode, routing.GetLocalVariableAddress(this->Off.StackFrameIndex, this->Off.UniqueID));
	//MyBytecodeInstruction::EncodeObject(bytecode, this->Size);
}

/* CVIF */
InstructionCVIF::InstructionCVIF(ConditionFlags condition, byte size, IntegerSignedness signedness) : MyBytecodeInstruction(Bytecode::CVIF, condition), Size(size), Signed(signedness) {}

void InstructionCVIF::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
	MyBytecodeInstruction::EncodeObject(bytecode, this->Size);
	bytecode.push_back(static_cast<byte>(this->Signed));
}

/* CVDF */
InstructionCVDF::InstructionCVDF(ConditionFlags condition) : MyBytecodeInstruction(Bytecode::CVDF, condition) {}

void InstructionCVDF::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
}

/* CVQF */
InstructionCVQF::InstructionCVQF(ConditionFlags condition) : MyBytecodeInstruction(Bytecode::CVQF, condition) {}

void InstructionCVQF::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
}

/* CVID */
InstructionCVID::InstructionCVID(ConditionFlags condition, byte size, IntegerSignedness signedness) : MyBytecodeInstruction(Bytecode::CVID, condition), Size(size), Signed(signedness) {}

void InstructionCVID::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
	MyBytecodeInstruction::EncodeObject(bytecode, this->Size);
	bytecode.push_back(static_cast<byte>(this->Signed));
}

/* CVFD */
InstructionCVFD::InstructionCVFD(ConditionFlags condition) : MyBytecodeInstruction(Bytecode::CVFD, condition) {}

void InstructionCVFD::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
}

/* CVQD */
InstructionCVQD::InstructionCVQD(ConditionFlags condition) : MyBytecodeInstruction(Bytecode::CVQD, condition) {}

void InstructionCVQD::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
}

/* CVIQ */
InstructionCVIQ::InstructionCVIQ(ConditionFlags condition, byte size, IntegerSignedness signedness) : MyBytecodeInstruction(Bytecode::CVIQ, condition), Size(size), Signed(signedness) {}

void InstructionCVIQ::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
	MyBytecodeInstruction::EncodeObject(bytecode, this->Size);
	bytecode.push_back(static_cast<byte>(this->Signed));
}

/* CVFQ */
InstructionCVFQ::InstructionCVFQ(ConditionFlags condition) : MyBytecodeInstruction(Bytecode::CVFQ, condition) {}

void InstructionCVFQ::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
}

/* CVDQ */
InstructionCVDQ::InstructionCVDQ(ConditionFlags condition) : MyBytecodeInstruction(Bytecode::CVDQ, condition) {}

void InstructionCVDQ::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
}

/* CVFI */
InstructionCVFI::InstructionCVFI(ConditionFlags condition, byte size, IntegerSignedness signedness) : MyBytecodeInstruction(Bytecode::CVFI, condition), Size(size), Signed(signedness) {}

void InstructionCVFI::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
	MyBytecodeInstruction::EncodeObject(bytecode, this->Size);
	bytecode.push_back(static_cast<byte>(this->Signed));
}

/* CVDI */
InstructionCVDI::InstructionCVDI(ConditionFlags condition, byte size, IntegerSignedness signedness) : MyBytecodeInstruction(Bytecode::CVDI, condition), Size(size), Signed(signedness) {}

void InstructionCVDI::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
	MyBytecodeInstruction::EncodeObject(bytecode, this->Size);
	bytecode.push_back(static_cast<byte>(this->Signed));
}

/* CVFI */
InstructionCVQI::InstructionCVQI(ConditionFlags condition, byte size, IntegerSignedness signedness) : MyBytecodeInstruction(Bytecode::CVQI, condition), Size(size), Signed(signedness) {}

void InstructionCVQI::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
	MyBytecodeInstruction::EncodeObject(bytecode, this->Size);
	bytecode.push_back(static_cast<byte>(this->Signed));
}

/* CSFM */
InstructionCSFM::InstructionCSFM(ConditionFlags condition, celestial_stack_id stack_frame_index) : MyBytecodeInstruction(Bytecode::CSFM, condition), StackFrame(stack_frame_index) {}

void InstructionCSFM::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
	MyBytecodeInstruction::EncodeObject(bytecode, routing.GetStackFrameSize(this->StackFrame));
	MyBytecodeInstruction::EncodeObject(bytecode, this->StackFrame);
}

/* DSFM */
InstructionDSFM::InstructionDSFM(ConditionFlags condition, bool force_run_gc) : MyBytecodeInstruction(Bytecode::DSFM, condition), ForceRunGarbageCollector(force_run_gc) {}

void InstructionDSFM::Encode(std::vector<byte>& bytecode, const MyRoutingTable& routing)
{
	MyBytecodeInstruction::Encode(bytecode, routing);
	bytecode.push_back(static_cast<byte>(this->ForceRunGarbageCollector));
}