# CMakeList.txt : CMake project for Celestial Programming Language (Revision 3), include source and define
# project specific logic here.
#
cmake_minimum_required (VERSION 3.8)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("Celestial Programming Language (Revision 3)")

# Add source to this project's executable.
add_executable (CMakeTarget "Celestial Programming Language (Revision 3).cpp" "Celestial Programming Language (Revision 3).h" "Headers/Compiletime/Storage/StoredObject.h" "Headers/Compiletime/TypeDef.h" "Headers/Utility/LinkerBytes.h" "Headers/Utility/StandardUtil.h" "Headers/Compiletime/Lexer/Lexer.h"   "Headers/Compiletime/Storage/ObjectStorage.h" "Headers/Utility/Stream.h"  "Headers/Runtime/MemoryManager.h" "Sources/Runtime/MemoryManager.cpp" "Sources/Runtime/Exceptions.cpp" "Headers/Linktime/BytecodeEncoder.h" "Sources/Linktime/BytecodeEncoder.cpp" "Headers/Runtime/Interpreter.h" "Sources/Runtime/Interpreter.cpp" "Headers/Utility/ArgumentParser.h" "Sources/Utility/ArgumentParser.cpp" "Headers/Compiletime/Compiler.h" "Sources/Compiletime/Compiler.cpp" "Sources/Compiletime/Lexer/Lexer.cpp" "Sources/Utility/StandardUtil.cpp" "Headers/Compiletime/Grammar.h" "Sources/Compiletime/Grammar.cpp" "Headers/Utility/Qualifiers.h" "Sources/Utility/Qualifiers.cpp" "Headers/Compiletime/Objects/ClassDef.h" "Headers/Compiletime/Objects/Functions.h" "Headers/Compiletime/Util/Arguments.h" "Headers/Compiletime/Util/Parameters.h" "Headers/Compiletime/Storage/FunctionalObject.h" "Headers/Compiletime/CompileError.h" "Headers/Compiletime/Result.h" "Sources/Compiletime/CompileError.cpp" "Sources/Compiletime/Result.cpp" "Headers/Compiletime/Objects/GeneralObject.h" "Headers/Utility/BigInteger.h"  "Sources/Compiletime/Objects/Functions.cpp" "Sources/Compiletime/TypeDef.cpp" "Sources/Compiletime/Util/Parameters.cpp" "Sources/Compiletime/Objects/ClassDef.cpp" "Sources/Compiletime/Storage/ObjectStorage.cpp" "Headers/Compiletime/Storage/LayerScope.h" "Sources/Compiletime/Storage/StoredObject.cpp" "Sources/Compiletime/Storage/LayerScope.cpp" "Sources/Compiletime/Objects/GeneralObject.cpp" "Headers/Compiletime/Objects/ConstantObject.h" "Sources/Compiletime/Objects/ConstantObject.cpp" "Sources/Compiletime/Util/Arguments.cpp" "Sources/Compiletime/Storage/FunctionalObject.cpp" "Headers/Compiletime/Util/MetaData.h" "Sources/Compiletime/Util/MetaData.cpp" "Sources/Compiletime/Objects/ModuleObject.cpp" "Headers/Compiletime/Objects/NamespaceDef.h" "Sources/Compiletime/Objects/NamespaceDef.cpp" "Headers/Compiletime/Util/GenericConstraint.h" "Sources/Compiletime/Util/GenericConstraint.cpp" "Headers/Compiletime/Objects/EnumDef.h" "Sources/Compiletime/Objects/EnumDef.cpp" "Headers/Compiletime/Util/GenericType.h" "Sources/Compiletime/Util/GenericType.cpp" "Headers/Compiletime/Util/Common.h" "Headers/Linktime/BytecodeInstruction.h" "Sources/Linktime/BytecodeInstruction.cpp" "Headers/Linktime/RoutingTable.h" "Sources/Linktime/RoutingTable.cpp" "Headers/Utility/Identifier.h" "Sources/Utility/Identifier.cpp" "Headers/Runtime/Operations.h" "Sources/Runtime/Operations.cpp")

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET CMakeTarget PROPERTY CXX_STANDARD 26)
endif()

# TODO: Add tests and install targets if needed.
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} /STACK:1073741824")