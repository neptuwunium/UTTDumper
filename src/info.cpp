// SPDX-FileCopyrightText: 2026 Neptuwunium
// SPDX-FileCopyrightText: 2024 Razmoth
//
// SPDX-License-Identifier: MIT

#include <info.h>
#include <utils.h>
#include <rtti.h>
#include <vector>
#include <utility>
#include <iostream>

namespace UTTD {
    Info::Info(const Engine& engine, 
        Unity::TransferInstruction release = Unity::TransferInstruction::SerializeGameRelease, 
        Unity::TransferInstruction editor = Unity::TransferInstruction::None) {
        version = engine.version().str();
        strings = InfoString::s_makeList(engine.commonString());
        classes = InfoClass::s_makeList(engine, release, editor);
    }
    
    InfoClass::InfoClass(Unity::IRTTI& rtti) {
        name = rtti.name();
        nameSpace = rtti.nameSpace();
        fullName = rtti.fullName();
        module = rtti.module();
        typeID = rtti.typeID();
        base = rtti.base() != nullptr ? rtti.base()->name() : "";
        descendantCount = rtti.descendantCount();
        size = rtti.size();
        typeIndex = rtti.typeIndex();
        isAbstract = rtti.isAbstract();
        isSealed = rtti.isSealed();
        isEditorOnly = rtti.isEditorOnly();
        isStripped = rtti.isStripped();
    
        std::vector<std::shared_ptr<Unity::IRTTI>>& derived = rtti.derived();
        std::vector<std::string> names;
        std::transform(derived.begin(), derived.end(), std::back_inserter(names), [](std::shared_ptr<Unity::IRTTI> const& x) { return x != nullptr ? std::string(x->name()) : ""; });
        
        this->derived = names;
    }
    
    InfoNode::InfoNode(const Unity::ITypeTreeNode& node) {
        level = node.level();
        type = node.type();
        name = node.name();
        byteSize = node.byteSize();
        index = node.index();
        version = node.version();
        nodeType = static_cast<uint8_t>(node.nodeType());
        meta = static_cast<uint32_t>(node.meta());
    }
    
    InfoNode::InfoNode(const Unity::ITypeTreeNode& node, InfoNode* parent) : InfoNode(node) {
        this->parent = parent;
    }

    void InfoNode::hash(std::shared_ptr<MD4> md4) const {
        std::vector<uint8_t> vec;

        vec.assign(type.begin(), type.end());
        md4->update(vec);
        vec.assign(name.begin(), name.end());
        md4->update(vec);
        md4->update(byteSize);
        md4->update((int32_t)nodeType);
        md4->update((int32_t)version);
        md4->update((int32_t)(meta & 0x4000));
    }
    
    std::vector<InfoString> InfoString::s_makeList(const Unity::CommonString& commonString) {
        std::vector<InfoString> strings;

        for (const std::pair<const size_t, std::string_view>& i : commonString.strings()) {
            InfoString string{ i.first, i.second };
            strings.emplace_back(string);
        }

        return strings;
    }

    std::vector<std::shared_ptr<InfoClass>> InfoClass::s_makeList(const Engine& engine, Unity::TransferInstruction release, Unity::TransferInstruction editor) {
        std::vector<std::shared_ptr<InfoClass>> result;

        std::vector<std::shared_ptr<Unity::IRTTI>> types = engine.rtti().types();

        for (auto i : sorted(types, [&types](size_t a, size_t b) { return types[a]->typeID() < types[b]->typeID(); })) {
            const std::shared_ptr<Unity::IRTTI>& type = types[i];

            std::shared_ptr<InfoClass> infoClass = std::make_shared<InfoClass>(*type);
            
            std::shared_ptr<Unity::IRTTI> iter = type;
            while (iter->isAbstract()) {
                std::shared_ptr<Unity::IRTTI> base = iter->base();
                if (base == nullptr) {
                    break;
                }
                else {
                    iter.swap(base);
                }
            }

            if (iter->typeID() == 116) continue; // MonoManager

            if (contains(engine.options().exclude, iter->typeID())) {
                std::cout << std::format("Type {0} is excluded, skipping...", iter->name()) << std::endl;
                continue;
            }

            std::shared_ptr<Unity::INativeObject> object = engine.nativeObject().produce(*iter, 0, Unity::CreationMode::Default);

            if (object.get() != nullptr) {
                std::shared_ptr<Unity::ITypeTree> releaseTree = engine.typeTree().typeTree(*object, release);
                std::shared_ptr<Unity::ITypeTree> editorTree = engine.typeTree().typeTree(*object, editor);

                infoClass->releaseRootNode = InfoNode::s_rootNode(*releaseTree);
                infoClass->editorRootNode = InfoNode::s_rootNode(*editorTree);
            }

            result.emplace_back(infoClass);
        }

        return result;
    }

    std::shared_ptr<std::vector<InfoNode>> InfoNode::s_rootNode(const Unity::ITypeTree& typeTree) {
        std::vector<std::shared_ptr<Unity::ITypeTreeNode>> nodes = typeTree.nodes();

        auto ourNodes = std::make_shared<std::vector<InfoNode>>();
        for (const auto& node : nodes) {
            ourNodes->emplace_back(*node);
        }

        return ourNodes;
    }
}
