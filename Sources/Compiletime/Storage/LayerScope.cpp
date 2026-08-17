#include "../../../Headers/Compiletime/Storage/LayerScope.h"

#include "../../../Headers/Compiletime/Storage/StoredObject.h"

/* MyVariableInfo */

MyLayerScope::MyVariableInfo::MyVariableInfo() {}
MyLayerScope::MyVariableInfo::MyVariableInfo(const MyStoredObject* variable) :
	IsConstant(variable->GetType().GetTypeQualifiers().HasQualifier(MyTypeQualifiers::Qualifiers::CONST)),
	IsStatic(variable->GetType().GetTypeQualifiers().HasQualifier(MyTypeQualifiers::Qualifiers::STATIC)),
	IsAutoRef(variable->GetType().GetTypeQualifiers().HasQualifier(MyTypeQualifiers::Qualifiers::AUTOREF)),
	UniqueID(variable->GetUniqueVariableID()), Size(variable->GetType().GetSize()), StackFrameIndex(variable->GetLayerScope().StackFrameIndex) {}

bool MyLayerScope::MyVariableInfo::operator== (const MyVariableInfo& other) const
{
	return this->UniqueID == other.UniqueID;
}

/* MyLayerScope */

bool MyLayerScope::operator== (const MyLayerScope& other) const
{
	return this->StackFrameIndex == other.StackFrameIndex;
}

void MyLayerScope::AddVariable(const MyStoredObject* variable)
{
	if (variable->IsCached()) throw std::runtime_error("Cannot place cached variable on stack");
	celestial_identifier_t variable_id = variable->GetUniqueVariableID();
	if (this->HasVariable(variable_id)) return;
	MyVariableInfo info(variable);
	
	if (info.IsStatic && info.IsConstant)
	{
		MyLayerScope* topmost = this->TopmostParent();
		info.StackFrameIndex = topmost->StackFrameIndex;
		topmost->ConstStaticLayerVariables[info.UniqueID] = info;
	}
	else if (info.IsAutoRef) this->AutoRefLayerVariables[info.UniqueID] = info;
	else if (info.IsStatic || this->ParentScope == nullptr)
	{
		MyLayerScope* topmost = this->TopmostParent();
		info.StackFrameIndex = topmost->StackFrameIndex;
		topmost->StaticLayerVariables[info.UniqueID] = info;
	}
	else if (info.IsConstant) this->ConstLayerVariables[info.UniqueID] = info;
	else this->LayerVariables[info.UniqueID] = (info);
}

bool MyLayerScope::HasVariable(celestial_identifier_t variable_id) const
{
	return this->LayerVariables.contains(variable_id) || this->AutoRefLayerVariables.contains(variable_id) || this->ConstLayerVariables.contains(variable_id) || this->ConstStaticLayerVariables.contains(variable_id) || this->StaticLayerVariables.contains(variable_id);
}

bool MyLayerScope::IsChildOf(const MyLayerScope& other) const
{
	const MyLayerScope* scope = this;
	do
	{
		std::cout << scope << '\n';
		if (*scope == other) return true;
	}
	while ((scope = scope->ParentScope) != nullptr);
	return false;
}

const MyLayerScope::MyVariableInfo* MyLayerScope::GetVariable(celestial_identifier_t variable_id) const
{
	const MyLayerScope* topmost = this->TopmostParent();
	if (this->LayerVariables.contains(variable_id)) return &this->LayerVariables.at(variable_id);
	else if (this->AutoRefLayerVariables.contains(variable_id)) return &this->AutoRefLayerVariables.at(variable_id);
	else if (this->ConstLayerVariables.contains(variable_id)) return &this->ConstLayerVariables.at(variable_id);
	else if (topmost->ConstStaticLayerVariables.contains(variable_id)) return &topmost->ConstStaticLayerVariables.at(variable_id);
	else if (topmost->StaticLayerVariables.contains(variable_id)) return &topmost->StaticLayerVariables.at(variable_id);
	else return nullptr;
}

MyLayerScope* MyLayerScope::TopmostParent()
{
	MyLayerScope* layer = this;
	while (layer->ParentScope != nullptr) layer = layer->ParentScope;
	return layer;
}
const MyLayerScope* MyLayerScope::TopmostParent() const
{
	const MyLayerScope* layer = this;
	while (layer->ParentScope != nullptr) layer = layer->ParentScope;
	return layer;
}

celestial_size_t MyLayerScope::GetFrameVariableSize() const
{
	celestial_size_t size = 0;
	for (const auto& [id, info] : this->LayerVariables) size += info.Size;
	for (const auto& [id, info] : this->AutoRefLayerVariables) size += info.Size;
	for (const auto& [id, info] : this->ConstLayerVariables) size += info.Size;

	if (this->ParentScope == nullptr)
	{
		for (const auto& [id, info] : this->ConstStaticLayerVariables) size += info.Size;
		for (const auto& [id, info] : this->StaticLayerVariables) size += info.Size;
	}

	return size;
}

CelestialIdentifier MyLayerScope::GetLocalVariableAddress(celestial_identifier_t variable_id) const
{
	celestial_variable_id offset = 0;
	const MyVariableInfo* variable = this->GetVariable(variable_id);
	if (variable == nullptr) throw std::runtime_error("No such variable");
	else if (this->ParentScope != nullptr && variable->IsStatic) throw std::runtime_error("Static variable");

	if (this->ParentScope == nullptr)
	{
		for (const auto& [id, info] : this->StaticLayerVariables)
		{
			if (id == variable_id) return { this->StackFrameIndex, offset };
			else offset += info.Size;
		}

		for (const auto& [id, info] : this->ConstStaticLayerVariables)
		{
			if (id == variable_id) return { this->StackFrameIndex, offset };
			else offset += info.Size;
		}

		for (const auto& [id, info] : this->AutoRefLayerVariables)
		{
			if (id == variable_id) return { this->StackFrameIndex, offset };
			else offset += info.Size;
		}
	}
	else
	{
		for (const auto& [id, info] : this->ConstLayerVariables)
		{
			if (id == variable_id) return { this->StackFrameIndex, offset };
			else offset += info.Size;
		}

		for (const auto& [id, info] : this->AutoRefLayerVariables)
		{
			if (id == variable_id) return { this->StackFrameIndex, offset };
			else offset += info.Size;
		}

		for (const auto& [id, info] : this->LayerVariables)
		{
			if (id == variable_id) return { this->StackFrameIndex, offset };
			else offset += info.Size;
		}
	}

	throw std::runtime_error("No such variable");
}

const std::map<celestial_identifier_t, MyLayerScope::MyVariableInfo>& MyLayerScope::GetConstStaticVariables() const
{
	return this->ConstStaticLayerVariables;
}
const std::map<celestial_identifier_t, MyLayerScope::MyVariableInfo>& MyLayerScope::GetStaticVariables() const
{
	return this->StaticLayerVariables;
}
const std::map<celestial_identifier_t, MyLayerScope::MyVariableInfo>& MyLayerScope::GetConstVariables() const
{
	return this->ConstLayerVariables;
}
const std::map<celestial_identifier_t, MyLayerScope::MyVariableInfo>& MyLayerScope::GetAutoRefVariables() const
{
	return this->AutoRefLayerVariables;
}
const std::map<celestial_identifier_t, MyLayerScope::MyVariableInfo>& MyLayerScope::GetVariables() const
{
	return this->LayerVariables;
}