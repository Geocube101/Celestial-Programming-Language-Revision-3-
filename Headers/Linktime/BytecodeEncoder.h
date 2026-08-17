#pragma once

#include "../Utility/StandardUtil.h"
#include "../Utility/Qualifiers.h"
#include "../Compiletime/Objects/ConstantObject.h"
#include "BytecodeInstruction.h"

class MyCallableParameters;
class MyStoredObject;

class MyBytecodeEncoder
{
public:
	static void CopyVariable(celestial_instruction_stack& instructions, ConditionFlags cond, const MyStoredObject* dst, const MyStoredObject* src, byte size = 0);

	/// <summary>
	/// Pushes a constant value on the stack
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	/// <param name="value">The primitive constant</param>
	/// <param name="size">The number of bits to push</param>
	static void PushConstant(celestial_instruction_stack& instructions, ConditionFlags cond, const MyPrimitiveConstant& value, byte size = 0);

	/// <summary>
	/// Pushes a pointer on the stack
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	/// <param name="src">The variable who's address to read</param>
	static void PushPointer(celestial_instruction_stack& instructions, ConditionFlags cond, const MyStoredObject* src);

	/// <summary>
	/// Pushes a variable on the stack
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	/// <param name="src">The variable to push from</param>
	/// <param name="size">The number of bits to push</param>
	static void PushVariable(celestial_instruction_stack& instructions, ConditionFlags cond, const MyStoredObject* src, byte size = 0);

	/// <summary>
	/// Pulls a variable off of the stack
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	/// <param name="dst">The variable to pull to</param>
	/// <param name="size">The number of bits to push</param>
	static void PullVariable(celestial_instruction_stack& instructions, ConditionFlags cond, const MyStoredObject* dst, byte size = 0);

	/// <summary>
	/// Sets a variable to a constant value
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	/// <param name="dst">The variable to set</param>
	/// <param name="value">The primitive constant</param>
	/// <param name="size">The number of bits to push</param>
	static void SetVariable(celestial_instruction_stack& instructions, ConditionFlags cond, const MyStoredObject* dst, const MyPrimitiveConstant& value, byte size = 0);

	/// <summary>
	/// Creates a pointer at dst reading src
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	/// <param name="dst">The variable to set</param>
	/// <param name="src">The variable to point to</param>
	static void CreatePointer(celestial_instruction_stack& instructions, ConditionFlags cond, const MyStoredObject* dst, const MyStoredObject* src);

	/// <summary>
	/// Creates a stack frame
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	/// <param name="stack_id">The stack frame's unique ID</param>
	static void CreateStackFrame(celestial_instruction_stack& instructions, ConditionFlags cond, celestial_stack_id stack_id);

	/// <summary>
	/// Destroys a stack frame.
	/// Pops the last frame off the stack
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	/// <param name="force_run_gc">Whether the garbage collector should be forcebly run</param>
	static void DestroyStackFrame(celestial_instruction_stack& instructions, ConditionFlags cond, bool force_run_gc);

	/// <summary>
	/// Converts an integer to a float
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	/// <param name="integer_type">The integer type</param>
	static void ConvertIntegerToFloat(celestial_instruction_stack& instructions, ConditionFlags cond, const MyTypeDef& integer_type);

	/// <summary>
	/// Converts a double to a float
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	static void ConvertDoubleToFloat(celestial_instruction_stack& instructions, ConditionFlags cond);

	/// <summary>
	/// Converts a quadruple to a float
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	static void ConvertQuadrupleToFloat(celestial_instruction_stack& instructions, ConditionFlags cond);

	/// <summary>
	/// Converts an integer to a double
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	/// <param name="integer_type">The integer type</param>
	static void ConvertIntegerToDouble(celestial_instruction_stack& instructions, ConditionFlags cond, const MyTypeDef& integer_type);

	/// <summary>
	/// Converts a float to a double
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	static void ConvertFloatToDouble(celestial_instruction_stack& instructions, ConditionFlags cond);

	/// <summary>
	/// Converts a quadruple to a double
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	static void ConvertQuadrupleToDouble(celestial_instruction_stack& instructions, ConditionFlags cond);

	/// <summary>
	/// Converts an integer to a quadruple
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	/// <param name="integer_type">The integer type</param>
	static void ConvertIntegerToQuadruple(celestial_instruction_stack& instructions, ConditionFlags cond, const MyTypeDef& integer_type);

	/// <summary>
	/// Converts a float to a quadruple
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	static void ConvertFloatToQuadruple(celestial_instruction_stack& instructions, ConditionFlags cond);

	/// <summary>
	/// Converts a double to a quadruple
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	static void ConvertDoubleToQuadruple(celestial_instruction_stack& instructions, ConditionFlags cond);

	/// <summary>
	/// Converts a float to an integer
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	/// <param name="integer_type">The integer type</param>
	static void ConvertFloatToInteger(celestial_instruction_stack& instructions, ConditionFlags cond, const MyTypeDef& integer_type);

	/// <summary>
	/// Converts a double to an integer
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	/// <param name="integer_type">The integer type</param>
	static void ConvertDoubleToInteger(celestial_instruction_stack& instructions, ConditionFlags cond, const MyTypeDef& integer_type);

	/// <summary>
	/// Converts a quadruple to an integer
	/// </summary>
	/// <param name="instructions">The instructions list</param>
	/// <param name="cond">The instruction condition</param>
	/// <param name="integer_type">The integer type</param>
	static void ConvertQuadrupleToInteger(celestial_instruction_stack& instructions, ConditionFlags cond, const MyTypeDef& integer_type);
};