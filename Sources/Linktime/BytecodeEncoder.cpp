#include "../../Headers/Linktime/BytecodeEncoder.h"

#include "../../Headers/Compiletime/Util/Parameters.h"
#include "../../Headers/Compiletime/Storage/StoredObject.h"
#include "../../Headers/Compiletime/Storage/ObjectStorage.h"
#include "../../Headers/Compiletime/TypeDef.h"

void MyBytecodeEncoder::CopyVariable(celestial_instruction_stack& instructions, ConditionFlags cond, const MyStoredObject* dst, const MyStoredObject* src, byte size)
{
	if (size == 0)
	{
		byte src_size = static_cast<byte>(src->GetType().GetSize());
		byte dst_size = static_cast<byte>(dst->GetType().GetSize());
		size = min(src_size, dst_size);
	}

	MyBytecodeEncoder::PushVariable(instructions, cond, src, size);
	MyBytecodeEncoder::PullVariable(instructions, cond, dst, size);
}

void MyBytecodeEncoder::PushConstant(celestial_instruction_stack& instructions, ConditionFlags cond, const MyPrimitiveConstant& value, byte size)
{
	instructions.push_back(std::make_shared<InstructionVSET>(cond, value));
}

void MyBytecodeEncoder::PushPointer(celestial_instruction_stack& instructions, ConditionFlags cond, const MyStoredObject* src)
{
	instructions.push_back(std::make_shared<InstructionCPTR>(cond, src));
}

void MyBytecodeEncoder::PushVariable(celestial_instruction_stack& instructions, ConditionFlags cond, const MyStoredObject* src, byte size)
{
	const MyTypeDef& type = src->GetType();
	if (!type.IsPointerLike() && !type.IsPrimitive()) throw std::runtime_error("Cannot push non-primitive variable");
	instructions.push_back(std::make_shared<InstructionVPSH>(cond, src, (size == 0) ? type.GetSize() : size));
}

void MyBytecodeEncoder::PullVariable(celestial_instruction_stack& instructions, ConditionFlags cond, const MyStoredObject* dst, byte size)
{
	const MyTypeDef& type = dst->GetType();
	if (!type.IsPointerLike() && !type.IsPrimitive()) throw std::runtime_error("Cannot pull non-primitive variable");
	instructions.push_back(std::make_shared<InstructionVPLL>(cond, dst, (size == 0) ? type.GetSize() : size));
}

void MyBytecodeEncoder::SetVariable(celestial_instruction_stack& instructions, ConditionFlags cond, const MyStoredObject* dst, const MyPrimitiveConstant& value, byte size)
{
	const MyTypeDef& type = dst->GetType();
	if (!type.IsPointerLike() && !type.IsPrimitive()) throw std::runtime_error("Cannot set non-primitive variable");
	instructions.push_back(std::make_shared<InstructionMSET>(cond, dst, value, (size == 0) ? type.GetSize() : size));
}

void MyBytecodeEncoder::CreatePointer(celestial_instruction_stack& instructions, ConditionFlags cond, const MyStoredObject* dst, const MyStoredObject* src)
{
	if (!dst->GetType().IsPointerLike()) throw std::runtime_error("Destination is not a pointer");
	MyBytecodeEncoder::PushPointer(instructions, cond, src);
	MyBytecodeEncoder::PullVariable(instructions, cond, dst);
}

void MyBytecodeEncoder::CreateStackFrame(celestial_instruction_stack& instructions, ConditionFlags cond, celestial_stack_id stack_id)
{
	instructions.push_back(std::make_shared<InstructionCSFM>(cond, stack_id));
}

void MyBytecodeEncoder::DestroyStackFrame(celestial_instruction_stack& instructions, ConditionFlags cond, bool force_run_gc)
{
	instructions.push_back(std::make_shared<InstructionDSFM>(cond, force_run_gc));
}

void MyBytecodeEncoder::ConvertIntegerToFloat(celestial_instruction_stack& instructions, ConditionFlags cond, const MyTypeDef& integer_type)
{
	if (MyTypeDef::IsIntegral(integer_type.GetPrimitiveType())) throw std::runtime_error("Integer type is not integer");
	instructions.push_back(std::make_shared<InstructionCVIF>(cond, integer_type.GetSize(), integer_type.GetIntegerSignedness()));
}

void MyBytecodeEncoder::ConvertDoubleToFloat(celestial_instruction_stack& instructions, ConditionFlags cond)
{
	instructions.push_back(std::make_shared<InstructionCVDF>(cond));
}

void MyBytecodeEncoder::ConvertQuadrupleToFloat(celestial_instruction_stack& instructions, ConditionFlags cond)
{
	instructions.push_back(std::make_shared<InstructionCVQF>(cond));
}

void MyBytecodeEncoder::ConvertIntegerToDouble(celestial_instruction_stack& instructions, ConditionFlags cond, const MyTypeDef& integer_type)
{
	if (MyTypeDef::IsIntegral(integer_type.GetPrimitiveType())) throw std::runtime_error("Integer type is not integer");
	instructions.push_back(std::make_shared<InstructionCVID>(cond, integer_type.GetSize(), integer_type.GetIntegerSignedness()));
}

void MyBytecodeEncoder::ConvertFloatToDouble(celestial_instruction_stack& instructions, ConditionFlags cond)
{
	instructions.push_back(std::make_shared<InstructionCVFD>(cond));
}

void MyBytecodeEncoder::ConvertQuadrupleToDouble(celestial_instruction_stack& instructions, ConditionFlags cond)
{
	instructions.push_back(std::make_shared<InstructionCVQD>(cond));
}

void MyBytecodeEncoder::ConvertIntegerToQuadruple(celestial_instruction_stack& instructions, ConditionFlags cond, const MyTypeDef& integer_type)
{
	if (MyTypeDef::IsIntegral(integer_type.GetPrimitiveType())) throw std::runtime_error("Integer type is not integer");
	instructions.push_back(std::make_shared<InstructionCVIQ>(cond, integer_type.GetSize(), integer_type.GetIntegerSignedness()));
}

void MyBytecodeEncoder::ConvertFloatToQuadruple(celestial_instruction_stack& instructions, ConditionFlags cond)
{
	instructions.push_back(std::make_shared<InstructionCVFQ>(cond));
}

void MyBytecodeEncoder::ConvertDoubleToQuadruple(celestial_instruction_stack& instructions, ConditionFlags cond)
{
	instructions.push_back(std::make_shared<InstructionCVDQ>(cond));
}

void MyBytecodeEncoder::ConvertFloatToInteger(celestial_instruction_stack& instructions, ConditionFlags cond, const MyTypeDef& integer_type)
{
	if (MyTypeDef::IsIntegral(integer_type.GetPrimitiveType())) throw std::runtime_error("Integer type is not integer");
	instructions.push_back(std::make_shared<InstructionCVFI>(cond, integer_type.GetSize(), integer_type.GetIntegerSignedness()));
}

void MyBytecodeEncoder::ConvertDoubleToInteger(celestial_instruction_stack& instructions, ConditionFlags cond, const MyTypeDef& integer_type)
{
	if (MyTypeDef::IsIntegral(integer_type.GetPrimitiveType())) throw std::runtime_error("Integer type is not integer");
	instructions.push_back(std::make_shared<InstructionCVDI>(cond, integer_type.GetSize(), integer_type.GetIntegerSignedness()));
}

void MyBytecodeEncoder::ConvertQuadrupleToInteger(celestial_instruction_stack& instructions, ConditionFlags cond, const MyTypeDef& integer_type)
{
	if (MyTypeDef::IsIntegral(integer_type.GetPrimitiveType())) throw std::runtime_error("Integer type is not integer");
	instructions.push_back(std::make_shared<InstructionCVQI>(cond, integer_type.GetSize(), integer_type.GetIntegerSignedness()));
}