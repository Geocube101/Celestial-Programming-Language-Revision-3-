#pragma once

#include <map>

#include "../Utility/StandardUtil.h"
#include "../Utility/Identifier.h"

class MyObjectStorage;
class MyStoredObject;
struct MyLayerScope;

class MyRoutingTable
{
private:
	std::map<celestial_stack_id, const MyLayerScope*> LayerFrames;
public:
	const MyObjectStorage* Storage;

	MyRoutingTable();
	MyRoutingTable(const MyObjectStorage* storage);
	~MyRoutingTable() noexcept;

	celestial_stack_id GetStackFrameParent(celestial_stack_id stack_frame_index) const;

	celestial_size_t GetStackFrameSize(celestial_stack_id stack_frame_index) const;

	celestial_size_t GetStackFrameCount(celestial_stack_id stack_frame_index) const;

	CelestialIdentifier GetLocalVariableAddress(celestial_stack_id stack_frame_index, celestial_identifier_t variable_id) const;

	celestial_size_t GetStackSize() const;
};