#include "AGRemapCore/data/IniFixData/WWMISections.h"

#include <algorithm>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/constants/WWMINames.h"
#include "AGRemapCore/model/IniSectionText.h"
#include "AGRemapCore/model/IniNamingTools.h"

namespace AGRemapCore {

    std::string WWMISections::mergeListName(const Skeleton& skeleton, int slot) {
        return skeleton.name("CommandListMergeSlot" + std::to_string(slot));
    }

    WWMISections::Bypasses WWMISections::gameBones(const Skeleton& skeleton) {
        return {{IniKeywords::WWMIBoneDataCb, skeleton.name(IniKeywords::Resource + std::string("GameBoneData"))},
                {IniKeywords::WWMIExtraBoneDataCb, skeleton.name(IniKeywords::Resource + std::string("GameExtraBoneData"))}};
    }

    std::unique_ptr<WWMISections::Section> WWMISections::hideSection(Z3Context& z3, const Hide& hide) {
        SectionText text(z3, hide.name);
        text.prefix(hide.comment)
            .keys({{IniKeywords::Hash, hide.vb0Hash},
                   {IniKeywords::MatchFirstIndex, hide.indexOffset},
                   {IniKeywords::MatchIndexCount, hide.indexCount}});
        text.key(IniKeywords::WWMIObjectDetected, "1");
        text.open(IniKeywords::WWMIModEnabled);

        if (!hide.legacyMergeList.empty()) {
            for (const auto& [reg, resource] : hide.gameBones) {
                text.key(resource, IniKeywords::Ref + " " + reg);
            }
            text.key(IniKeywords::Run, hide.legacyMergeList);
            for (const auto& [reg, resource] : hide.gameBones) {
                text.key(reg, IniKeywords::Ref + " " + resource);
            }
            text.key(IniKeywords::Handling, IniKeywords::Skip);
        } else {
            if (!hide.mergeWindowList.empty()) {
                // Unconditional: these mods keep no `$state_id`, so a latch never fires and a hidden slot's window
                // never reaches the fix's skeleton. The merge is idempotent, so running it per draw is waste rather
                // than a fault.
                text.keys({{IniKeywords::WWMIVgOffset, hide.vgOffset},
                           {IniKeywords::WWMIVgCount, hide.vgCount},
                           {IniKeywords::Run, hide.mergeWindowList}});
            } else {
                const std::string state = IniKeywords::WWMIStateId + "_" + hide.slot;
                text.key(IniKeywords::Local + " " + state)
                    .open(state + " != $state_id")
                    .keys({{state, IniKeywords::WWMIStateId},
                           {IniKeywords::WWMIVgOffset, hide.vgOffset},
                           {IniKeywords::WWMIVgCount, hide.vgCount},
                           {IniKeywords::Run, hide.mergeSkeletonList}})
                    .close();
            }

            text.open(IniKeywords::WWMIMergedSkeleton + " !== " + IniKeywords::Null)
                .key(IniKeywords::Handling, IniKeywords::Skip)
                .close();
        }

        if (!hide.stashed.empty()) {
            text.open(IniKeywords::WWMIColourTarget + " !== " + IniKeywords::Null).keys(hide.stashed).close();
        }

        return text.close().build();
    }

    namespace {
        // a name of one table of a blend remap: the bare name where the remap has one table
        std::string tableName(const std::string& name, std::size_t table, std::size_t tables) {
            return tables > 1 ? name + "Table" + std::to_string(table) : name;
        }
    }

    std::string WWMISections::blendRemapInitList(const BlendRemap& blendRemap, std::size_t table) {
        return blendRemap.name(tableName("CommandListBlendRemap", table, blendRemap.tables));
    }

    WWMISections::KVPs WWMISections::skeletonTable(const Skeleton& skeleton, std::size_t table) {
        KVPs result;
        const std::size_t tables = skeleton.blendRemapTables.size();
        if (tables > 1) {
            for (const char* name : {"RemappedSkeleton", "ExtraRemappedSkeleton"}) {
                const std::string resource = IniKeywords::Resource + std::string(name);
                result.emplace_back(skeleton.name(resource), IniKeywords::Ref + " " + skeleton.name(tableName(resource, table, tables)));
            }
        }

        return result;
    }

    // What a mod from before WWMI's merged skeleton has none of: the two skeleton buffers and their read-only copies,
    // the marker on the game's bone-data constant buffer, and one merge list per target slot -- each gated on the
    // marker, so a pass with something else in that slot cannot merge junk into the skeleton.
    std::vector<std::unique_ptr<WWMISections::Section>> WWMISections::skeletonSections(Z3Context& z3, const Skeleton& skeleton,
                                                                                        bool parksGameBones) {
        std::vector<std::unique_ptr<Section>> sections;
        const std::string merged = skeleton.name(IniKeywords::WWMIMergedSkeleton);
        const std::string mergedRW = skeleton.name(IniKeywords::WWMIMergedSkeleton + "RW");
        const std::string extra = skeleton.name(IniKeywords::WWMIExtraMergedSkeleton);
        const std::string extraRW = skeleton.name(IniKeywords::WWMIExtraMergedSkeleton + "RW");
        sections.push_back(SectionText(z3, merged).build());
        sections.push_back(SectionText(z3, extra).build());
        if (parksGameBones) {
            for (const auto& bypass : gameBones(skeleton)) {
                sections.push_back(SectionText(z3, bypass.second).build());
            }
        }
        for (const std::string& name : {mergedRW, extraRW}) {
            sections.push_back(SectionText(z3, name)
                       .keys({{IniKeywords::Type, IniKeywords::RWBuffer},
                              {IniKeywords::Format, IniKeywords::FormatR32G32B32A32Float},
                              {IniKeywords::Array, std::to_string(skeleton.mergedSkeletonSlots)}})
                       .build());
        }

        sections.push_back(SectionText(z3, skeleton.name("TextureOverrideMarkBoneDataCB"))
                   .keys({{IniKeywords::Hash, skeleton.cb4Hash},
                          {IniKeywords::MatchPriority, "0"},
                          {IniKeywords::FilterIndex, WWMINames::BoneDataFilter}})
                   .build());

        // The private skeleton a blend remap needs, gathered right after the merge:
        // SkeletonRemapper writes remapped[i] = merged[forward[i]], so a vertex whose
        // blend names LOCAL i reaches the bone forward[i] -- which is how an 8-bit index
        // addresses a 420-slot skeleton at all. Bound in place of the merged one.
        const std::string remappedRW = skeleton.name(IniKeywords::Resource + std::string("RemappedSkeletonRW"));
        const std::string remapped = skeleton.name(IniKeywords::Resource + std::string("RemappedSkeleton"));
        const std::string extraRemappedRW = skeleton.name(IniKeywords::Resource + std::string("ExtraRemappedSkeletonRW"));
        const std::string extraRemapped = skeleton.name(IniKeywords::Resource + std::string("ExtraRemappedSkeleton"));
        const std::size_t tables = skeleton.blendRemapTables.size();
        const auto gathered = [&skeleton, tables](const std::string& name, std::size_t table) {
            return skeleton.name(tableName(IniKeywords::Resource + name, table, tables));
        };
        if (skeleton.remapped) {
            for (const std::string& name : {remapped, extraRemapped, remappedRW, extraRemappedRW}) {
                sections.push_back(SectionText(z3, name).build());
            }

            for (std::size_t table = 0; tables > 1 && table < tables; ++table) {
                for (const char* name : {"RemappedSkeleton", "ExtraRemappedSkeleton"}) {
                    sections.push_back(SectionText(z3, gathered(name, table)).build());
                }
            }
        }

        // The remap, run ONCE PER FRAME from the COMPLETE merged skeleton rather than per draw
        // from a partly filled one (2026-10-02).
        //
        // WWMI's own design: each component's draw merges its window into a persistent RW
        // buffer, and `[Present]` snapshots the result and remaps it, so the NEXT frame's draws
        // all bind one complete skeleton. Remapping inside each draw instead reads a buffer
        // holding only the windows merged so far this frame -- which differs per slot and per
        // frame, so the render comes out UNSTABLE rather than wrong: five reloads of one mod,
        // same files and same build, gave four different pictures.
        //
        // Anchored on the frame's first remapped draw rather than on `[Present]`, which is
        // equivalent -- nothing but these merge lists writes the RW buffer, so between
        // `[Present]` and the first draw it still holds exactly the previous frame's complete
        // merge. It also keeps the hook inside the fix's OWN sections: the mod's `[Present]` is
        // the host's, and no .ini in the corpus carries two of them, so appending one would bet
        // on 3dmigoto merging duplicate sections within a file, which nothing here establishes.
        //
        // `$state_id` is the host's frame counter, flipped once a frame at `[Present]`.
        if (skeleton.remapped) {
            // NO FRAME LATCH (2026-10-02). It was latched on `$state_id`, which the identity mod
            // maintains and a real WWMI Tools mod of the current generation does NOT -- it declares
            // `global $state_id = 0`, never assigns it, and keeps its own `$merge_status_id`. The
            // latch then read 0 != 0 forever: `if $remapped_state != $state_id: false` 118841 times
            // and true ZERO in 3dmigoto's log, so the remap never ran, the remapped skeleton was
            // never created, and binding that null UNBOUND vs-cb4 -- an invisible model.
            //
            // Unconditional costs a few dispatches a frame and needs no frame counter, because the
            // property that matters never came from the latch: the merged RW buffer is PERSISTENT
            // and accumulates, so at any draw it holds every window from this frame or the last, and
            // a remap taken at any point reads a COMPLETE skeleton. That is what moving it out of
            // the per-draw path was for, and it survives a mod that keeps no frame counter.
            SectionText remap(z3, skeleton.name(WWMINames::RemapMergedSkeletonList));
            for (const auto& cb : {std::make_tuple(mergedRW, merged, remappedRW, "RemappedSkeleton"),
                                   std::make_tuple(extraRW, extra, extraRemappedRW, "ExtraRemappedSkeleton")}) {
                remap.keys({{std::get<1>(cb), IniKeywords::Copy + " " + std::get<0>(cb)},
                                {IniKeywords::WWMIRemapperForwardReg, skeleton.blendRemapForward},
                                {IniKeywords::WWMIBlendRemapId, "0"},
                                {IniKeywords::WWMIVgCount, std::to_string(tables > 1 ? skeleton.blendRemapTables[0] : skeleton.blendRemapBones)},
                                {IniKeywords::WWMIRemapperSkeletonReg, std::get<1>(cb)},
                                // Seeded from the merged RW, which is declared with a size. An empty
                                // resource bound to `cs-u5` has no backing buffer: the dispatch writes
                                // nowhere, the `copy` below then finds no source, and binding that null
                                // UNBINDS the slot -- invisible rather than wrong.
                                {std::get<2>(cb), IniKeywords::Copy + " " + std::get<0>(cb)},
                                {IniKeywords::WWMIRemapperOutReg, std::get<2>(cb)},
                                {IniKeywords::Run, IniKeywords::WWMISkeletonRemapper},
                                {gathered(std::get<3>(cb), 0), IniKeywords::Copy + " " + std::get<2>(cb)}});

                // ...and each further table's, gathered through the same buffer
                for (std::size_t table = 1; table < tables; ++table) {
                    remap.keys({{IniKeywords::WWMIBlendRemapId, std::to_string(table)},
                                {IniKeywords::WWMIVgCount, std::to_string(skeleton.blendRemapTables[table])},
                                // the remapper unbinds its output after every run
                                {IniKeywords::WWMIRemapperOutReg, std::get<2>(cb)},
                                {IniKeywords::Run, IniKeywords::WWMISkeletonRemapper},
                                {gathered(std::get<3>(cb), table), IniKeywords::Copy + " " + std::get<2>(cb)}});
                }
            }

            sections.push_back(remap.build());
        }

        // The merge a HIDDEN slot runs. A target slot nothing is remapped onto still
        // contributes bones -- Chisa's [391, 419) carries bone 409, which 1185 of the identity
        // mod's weighted influence slots name -- and its `...RemapHide` section used to run the
        // host's copied `CommandListMergeSkeleton`, which writes the MOD's merged skeleton,
        // sized for the source. The bone was then never written into the buffer the remap
        // reads, so every vertex on it skinned against a zero matrix and collapsed to the
        // origin -- and a triangle with one corner there is a plane across the scene.
        //
        // Merge only, no bind: the caller sets vg_offset / vg_count and the draw is skipped.
        if (skeleton.remapped) {
            SectionText window(z3, skeleton.name(WWMINames::MergeWindowList));
            window.key(IniKeywords::WWMICustomMeshScale, "1.00");
            for (const auto& cb : {std::make_pair(IniKeywords::WWMIBoneDataCb, mergedRW),
                                   std::make_pair(IniKeywords::WWMIExtraBoneDataCb, extraRW)}) {
                window.open(cb.first + " == " + WWMINames::BoneDataFilter)
                      .keys({{IniKeywords::WWMIMergerBonesReg, IniKeywords::Ref + " " + cb.first},
                             {IniKeywords::WWMIMergerSkeletonReg, cb.second},
                             {IniKeywords::Run, IniKeywords::WWMISkeletonMerger}})
                      .close();
            }

            sections.push_back(window.build());
        }

        for (std::size_t slot = 0; slot < skeleton.slotWindows.size(); ++slot) {
            const auto& s = skeleton.slotWindows[slot];
            SectionText mergeList(z3, mergeListName(skeleton, static_cast<int>(slot)));
            if (skeleton.remapped && !skeleton.latched) {
                // Only without a frame latch (see latchEdits): a remap here runs before
                // EVERY slot's merge and so reads a buffer whose windows differ in age.
                mergeList.key(IniKeywords::Run, skeleton.name(WWMINames::RemapMergedSkeletonList));
            }

            // WWMI Tools' own `elif vs-cb3` branch. Decided BEFORE anything is rebound: a
            // `vs-cbN == filter` test reads the buffer bound at that moment, and once vs-cb4
            // holds the fix's own skeleton it no longer carries the marker.
            const std::string Cb3Only = "$cb3_only";
            if (skeleton.currentPoseInCb3Only) {
                mergeList.key(IniKeywords::Local + " " + Cb3Only)
                         .key(Cb3Only, "0")
                         .open(IniKeywords::WWMIExtraBoneDataCb + " == " + WWMINames::BoneDataFilter + " && " + IniKeywords::WWMIBoneDataCb + " != " + WWMINames::BoneDataFilter)
                         .key(Cb3Only, "1")
                         .close();
            }

            for (const auto& cb : {std::make_tuple(IniKeywords::WWMIBoneDataCb, mergedRW, merged, remappedRW, remapped),
                                   std::make_tuple(IniKeywords::WWMIExtraBoneDataCb, extraRW, extra, extraRemappedRW, extraRemapped)}) {
                const bool cb3 = std::get<0>(cb) == IniKeywords::WWMIExtraBoneDataCb;
                mergeList.open(std::get<0>(cb) + " == " + WWMINames::BoneDataFilter
                               + (cb3 && skeleton.currentPoseInCb3Only ? " && " + Cb3Only + " == 0" : ""))
                         .keys({{IniKeywords::WWMIVgOffset, s.first},
                                {IniKeywords::WWMIVgCount, s.second},
                                {IniKeywords::WWMICustomMeshScale, "1.00"},
                                {IniKeywords::WWMIMergerBonesReg, IniKeywords::Ref + " " + std::get<0>(cb)},
                                {IniKeywords::WWMIMergerSkeletonReg, std::get<1>(cb)},
                                {IniKeywords::Run, IniKeywords::WWMISkeletonMerger}});

                if (skeleton.remapped) {
                    // Bind what the frame's remap produced. The snapshot and the SkeletonRemapper
                    // dispatch that used to sit here moved into CommandListRemapMergedSkeleton,
                    // which runs once a frame from the complete merge.
                    mergeList.key(std::get<0>(cb), std::get<4>(cb));
                } else {
                    // The snapshot the two branches used to share, kept here so a legacy mod writes
                    // exactly the lines it wrote before.
                    mergeList.keys({{std::get<2>(cb), IniKeywords::Copy + " " + std::get<1>(cb)},
                                    {std::get<0>(cb), std::get<2>(cb)}});
                }

                mergeList.close();
            }

            // ...and a draw whose current pose is in vs-cb3 alone: into the MAIN skeleton
            if (skeleton.currentPoseInCb3Only) {
                mergeList.open(Cb3Only + " == 1")
                         .keys({{IniKeywords::WWMIVgOffset, s.first},
                                {IniKeywords::WWMIVgCount, s.second},
                                {IniKeywords::WWMICustomMeshScale, "1.00"},
                                {IniKeywords::WWMIMergerBonesReg, IniKeywords::Ref + " " + IniKeywords::WWMIExtraBoneDataCb},
                                {IniKeywords::WWMIMergerSkeletonReg, mergedRW},
                                {IniKeywords::Run, IniKeywords::WWMISkeletonMerger}});
                if (skeleton.remapped) {
                    mergeList.key(IniKeywords::WWMIExtraBoneDataCb, remapped);
                } else {
                    mergeList.keys({{merged, IniKeywords::Copy + " " + mergedRW}, {IniKeywords::WWMIExtraBoneDataCb, merged}});
                }

                mergeList.close();
            }

            // AND THE PREVIOUS POSE AGAIN, OUTSIDE THE GUARD (2026-10-03).
            //
            // The game does not set `boneDataFilter` on cb3 for every pass. Measured in a
            // frame dump of a remapped mod: five draws -- one for EVERY main body slot --
            // had cb4 replaced and cb3 still holding the TARGET's own skeleton, so the
            // shader reprojected our pose from hers. The motion is nonsense and TAA smears
            // a second body across the character: the "double ghost body" reported on every
            // mod of the pair AND on the identity mod, which is the target skin's own model
            // and so proves the fault is the remap rather than any mod's content.
            //
            // Binding the remapped PREVIOUS pose rather than the current one keeps genuine
            // motion vectors; both clear the smear in game, and this one does not flatten
            // the character's motion blur to zero. On a pass that does carry the marker the
            // guarded block above has already bound the same resource, so this is a no-op.
            //
            // NOT on a target with a see-through pass (extraPoseWhereMarked): such a pass keeps
            // its CAMERA in cb3, unmarked, and bones over it draw nothing (Mornye's legs).
            if (skeleton.extraPoseWhereMarked) {
                // the guarded block above has bound it
            } else if (skeleton.currentPoseInCb3Only) {
                mergeList.open(Cb3Only + " == 0")
                         .key(IniKeywords::WWMIExtraBoneDataCb, skeleton.remapped ? extraRemapped : extra)
                         .close();
            } else {
                mergeList.key(IniKeywords::WWMIExtraBoneDataCb, skeleton.remapped ? extraRemapped : extra);
            }

            sections.push_back(mergeList.build());
        }
        return sections;
    }

    // The blend remap's resources, and the one-time run of WWMI's BlendRemapper that rewrites the remapped blend's ids
    // into the remap's LOCAL space. The strided view is the fix's own declaration of the same file: `copy_desc` needs a
    // buffer with the blend's stride.
    std::vector<std::unique_ptr<WWMISections::Section>> WWMISections::blendRemapSections(Z3Context& z3, const BlendRemap& blendRemap) {
        std::vector<std::unique_ptr<Section>> sections;
        const std::string vertexVG = blendRemap.name(IniKeywords::WWMIBlendRemapVertexVGBuffer);
        const std::string forward = blendRemap.name(IniKeywords::WWMIBlendRemapForwardBuffer);
        const std::string reverse = blendRemap.name(IniKeywords::WWMIBlendRemapReverseBuffer);
        const std::string noStride = blendRemap.name(IniKeywords::Resource + std::string("BlendNoStride"));
        const std::string strided = blendRemap.name(IniKeywords::Resource + std::string("BlendStrided"));
        const std::string blendRW = blendRemap.name(IniKeywords::Resource + std::string("RemappedBlendBufferRW"));
        const std::string blendPath = blendRemap.blendFile;

        // no stride on the three the compute shader reads: a Buffer declared with one
        // cannot be addressed by a compute shader (wwmiIdentityMod.py's own note)
        for (const auto& entry : {std::make_pair(vertexVG, blendRemap.remapFile("VertexVG")),
                                  std::make_pair(forward, blendRemap.remapFile("Forward")),
                                  std::make_pair(reverse, blendRemap.remapFile("Reverse")),
                                  std::make_pair(noStride, blendPath)}) {
            sections.push_back(SectionText(z3, entry.first)
                       .keys({{IniKeywords::Type, IniKeywords::Buffer},
                              {IniKeywords::Format, entry.first == noStride ? IniKeywords::FormatR8UInt
                                                                 : IniKeywords::FormatR16UInt},
                              {IniKeywords::Filename, entry.second}})
                       .build());
        }

        sections.push_back(SectionText(z3, strided)
                   .keys({{IniKeywords::Type, IniKeywords::Buffer},
                          {IniKeywords::Format, IniKeywords::FormatR8UInt},
                          {IniKeywords::Stride, std::to_string(blendRemap.blendStride)},
                          {IniKeywords::Filename, blendPath}})
                   .build());
        sections.push_back(SectionText(z3, blendRW).build());

        // each table's own blend, whose ids are local to that table's skeleton
        for (std::size_t table = 0; table < blendRemap.tables; ++table) {
            const std::string blendOut = blendRemap.name(tableName(IniKeywords::Resource + std::string("RemappedBlendBuffer"), table, blendRemap.tables));
            sections.push_back(SectionText(z3, blendOut).build());
            sections.push_back(SectionText(z3, blendRemapInitList(blendRemap, table))
                       .key(IniKeywords::Local + " $blendRemapReady")
                       .open("!$blendRemapReady")
                       .keys({{IniKeywords::WWMICustomVertexCount, IniKeywords::WWMIMeshVertexCount},
                              {IniKeywords::WWMIWeightsPerVertexCount, std::to_string(blendRemap.influences)},
                              {IniKeywords::WWMIBlendRemapId, std::to_string(table)},
                              {IniKeywords::WWMIBlendRemapperReverseReg, IniKeywords::Ref + " " + reverse},
                              {IniKeywords::WWMIBlendRemapperVertexVGReg, IniKeywords::Ref + " " + vertexVG},
                              {blendRW, IniKeywords::Copy + " " + noStride},
                              {IniKeywords::WWMIBlendRemapperOutReg, IniKeywords::Ref + " " + blendRW},
                              {IniKeywords::Run, IniKeywords::WWMIBlendRemapper},
                              {blendOut, IniKeywords::Copy + " " + blendRW},
                              {blendOut, IniKeywords::CopyDesc + " " + strided},
                              {"$blendRemapReady", "1"}})
                       .close()
                       .key(blendRemap.blendReg, blendOut)
                       .build());
        }

        return sections;
    }

    WWMISections::Bypasses WWMISections::bypasses(const IniParseData& data, const std::string& sections,
                                                  const std::string& overrideList, const std::string& cleanupList,
                                                  const std::string& modName) {
        Bypasses result;
        if (data.sectionRows(sections, overrideList).empty() || data.sectionRows(sections, cleanupList).empty()) {
            return result;
        }

        const std::vector<std::string> already = data.buffersBoundBy(sections, cleanupList);
        for (const std::string& reg : data.buffersBoundBy(sections, overrideList)) {
            if (std::find(already.begin(), already.end(), reg) == already.end()) {
                result.emplace_back(reg, IniNamingTools::getRemapFixName(IniKeywords::Resource + "Bypass" + IniNamingTools::getRegTag(reg),
                                                                         modName));
            }
        }
        return result;
    }

    std::string WWMISections::restoreListName(const std::string& modName) {
        return IniNamingTools::getRemapFixName(IniKeywords::CommandList + "RestoreSharedResources", modName);
    }

    std::vector<std::unique_ptr<WWMISections::Section>> WWMISections::bypassSections(Z3Context& z3, const Bypasses& bypasses,
                                                                                      const std::string& restoreList) {
        std::vector<std::unique_ptr<Section>> sections;
        if (bypasses.empty()) {
            return sections;
        }
        for (const auto& bypass : bypasses) {
            sections.push_back(SectionText(z3, bypass.second).build());
        }
        SectionText restore(z3, restoreList);
        for (const auto& [reg, bypass] : bypasses) {
            restore.key(reg, IniKeywords::Ref + " " + bypass);
        }
        sections.push_back(restore.build());
        return sections;
    }

    std::vector<std::unique_ptr<WWMISections::Section>> WWMISections::shaderDrawSections(Z3Context& z3, const ShaderDraw& draw,
                                                                                          CustomShaderBackups& backups) {
        std::vector<std::unique_ptr<Section>> sections;
        const std::size_t passCount = std::max<std::size_t>(1, draw.passes.size());
        const std::string custom = draw.name(IniKeywords::CustomShader, "");
        const auto passName = [&custom](std::size_t p) {
            return p == 0 ? custom : custom + "Pass" + std::to_string(p);
        };

        KVPs runs = draw.before;
        for (std::size_t p = 0; p < passCount; ++p) {
            runs.emplace_back(IniKeywords::Run, passName(p));
        }
        runs = backups.wrap(runs, draw.assigned);

        const auto& fallback = draw.fallback;
        // the `else` that draws the range where the shader does not, unless there is nothing to draw there
        const auto elseFallback = [&fallback](SectionText& text) -> SectionText& {
            return fallback.first.empty() ? text : text.orElse().key(fallback.first, fallback.second);
        };
        SectionText list(z3, draw.name(IniKeywords::CommandList, ""));
        if (draw.afterTarget.empty()) {
            if (!draw.onlyWith.empty()) {
                list.open(draw.onlyWith + " !== null");
            }
            elseFallback(list.open(draw.onPlan).keys(runs)).close();
            if (!draw.onlyWith.empty()) {
                elseFallback(list).close();
            }
            sections.push_back(list.build());
        } else {
            // in each pass (told apart by the target resource) every awaited game draw counts once; the draw is
            // made by whichever comes last, the held-back draw itself or the last awaited one
            const std::string& target = draw.afterTarget;
            const std::string frame = "$" + draw.name("", "Frame");
            const std::string count = "$" + draw.name("", "Count");
            const std::string seen = draw.name(IniKeywords::Resource, "Seen");
            const std::string pending = draw.name(IniKeywords::Resource, "Pending");
            const auto carried = [&draw](const std::string& reg) {
                return draw.name(IniKeywords::Resource, "Carried" + IniNamingTools::getRegTag(reg));
            };
            const KVPs reset{{frame, "time"}, {seen, IniKeywords::Null}, {pending, IniKeywords::Null}, {count, "0"}};
            const std::string total = std::to_string(draw.afterDraws);
            const std::string ready = seen + " === " + target + " && " + count + " >= " + total;

            KVPs hold{{pending, IniKeywords::Ref + " " + target}};
            KVPs release;
            for (const std::string& reg : draw.afterCarried) {
                hold.emplace_back(carried(reg), IniKeywords::Ref + " " + reg);
                release.emplace_back(reg, IniKeywords::Ref + " " + carried(reg));
            }
            for (const auto& run : runs) {
                release.push_back(run);
            }
            release.emplace_back(pending, IniKeywords::Null);

            list.open(frame + " != time").keys(reset).close()
                .open(target + " === null");
            if (draw.onlyWith.empty()) {
                elseFallback(list.open(draw.onPlan).keys(runs)).close();
            } else if (!fallback.first.empty()) {
                list.key(fallback.first, fallback.second);
            }
            list.orElse()
                .open(draw.onPlan)
                    .open(ready).keys(runs)
                    .orElse().keys(hold)
                    .close();
            elseFallback(list).close()
                .close();
            sections.push_back(list.build());

            // what each awaited game draw runs
            sections.push_back(SectionText(z3, draw.name(IniKeywords::CommandList, "After"))
                                   .open(frame + " != time").keys(reset).close()
                                   .open(target + " !== null")
                                       .open(seen + " !== " + target).key(seen, IniKeywords::Ref + " " + target).key(count, "0").close()
                                       .key(count, count + " + 1")
                                       .open(pending + " === " + target + " && " + count + " >= " + total).keys(release).close()
                                   .close()
                                   .build());

            for (const std::string& name : {seen, pending}) {
                sections.push_back(SectionText(z3, name).build());
            }
            for (const std::string& reg : draw.afterCarried) {
                sections.push_back(SectionText(z3, carried(reg)).build());
            }
        }

        for (std::size_t p = 0; p < passCount; ++p) {
            KVPs lines = p < draw.passes.size() ? draw.passes[p] : KVPs{};
            lines.emplace_back(IniKeywords::DrawIndexed, draw.draw);
            sections.push_back(SectionText(z3, passName(p)).keys(lines).build());
        }
        return sections;
    }

    WWMISections::KVPs WWMISections::shaderDrawConstants(const ShaderDraw& draw) {
        if (draw.afterTarget.empty()) {
            return {};
        }
        return {{IniKeywords::Global + " $" + draw.name("", "Frame"), "-1"}, {IniKeywords::Global + " $" + draw.name("", "Count"), "0"}};
    }
}
