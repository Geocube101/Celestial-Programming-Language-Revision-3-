#include "../../Headers/Linktime/RoutingTable.h"

#include "../../Headers/Compiletime/Storage/LayerScope.h"
#include "../../Headers/Compiletime/Storage/ObjectStorage.h"
#include "../../Headers/Compiletime/Storage/StoredObject.h"

MyRoutingTable::MyRoutingTable() : Storage(nullptr) {}
MyRoutingTable::MyRoutingTable(const MyObjectStorage* storage) : Storage(storage)
{
	for (const MyLayerScope& layer : storage->GetAllScopeFrames())
	{
		this->LayerFrames[layer.StackFrameIndex] = &layer;
	}
}
MyRoutingTable::~MyRoutingTable() noexcept
{
	this->LayerFrames.clear();
}

celestial_stack_id MyRoutingTable::GetStackFrameParent(celestial_stack_id stack_frame_index) const
{
	const MyLayerScope* parent = this->LayerFrames.at(stack_frame_index)->ParentScope;
	return (parent == nullptr) ? 0 : parent->StackFrameIndex;
}

celestial_size_t MyRoutingTable::GetStackFrameSize(celestial_stack_id stack_frame_index) const
{
	return this->LayerFrames.at(stack_frame_index)->GetFrameVariableSize();
}

celestial_size_t MyRoutingTable::GetStackFrameCount(celestial_stack_id stack_frame_index) const
{
	return this->LayerFrames.at(stack_frame_index)->GetVariables().size();
}

CelestialIdentifier MyRoutingTable::GetLocalVariableAddress(celestial_stack_id stack_frame_index, celestial_identifier_t variable_id) const
{
	return this->LayerFrames.at(stack_frame_index)->GetLocalVariableAddress(variable_id);
}

celestial_size_t MyRoutingTable::GetStackSize() const
{
	celestial_size_t total_size = 0;
	for (const auto& [id, frame] : this->LayerFrames) total_size += frame->GetFrameVariableSize();
	return total_size;
}