#ifndef AGRemapCore_VertexColourFile_H
#define AGRemapCore_VertexColourFile_H
// ##### Credits

// ===== Anime Game Remap (AG Remap) =====
// Authors: Albert Gold#2696, NK#1321
//
// if you used it to remap your mods pls give credit for "Albert Gold#2696" and "Nhok0169"
// Special Thanks:
//   nguen#2011 (for support)
//   SilentNightSound#7430 (for internal knowdege so wrote the blendCorrection code)
//   HazrateGolabi#1364 (for being awesome, and improving the code)

// ##### EndCredits

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace AGRemapCore {
    /**
     * @brief
     @rst
     Reads and edits a vertex colour buffer (a WWMI mesh's ``Color.buf``): 4 bytes a vertex, one 8-bit channel each
     (``R8G8B8A8_UNORM``) :raw-html:`<br />` :raw-html:`<br />`
     A character's shader may read a channel of it the other character's shader ignores. A mod authored for the second
     often leaves that channel at its authoring tool's default (white), which the first then reads as a material input.
     #constantChannels over the game's own mesh says which channels a component holds at one value, #commonChannels
     what another character's slot mostly holds, and #agreed the values both agree on -- which #overwritten writes over
     a mod's buffer
     @endrst
     */
    class VertexColourFile {
        public:
            /**
             * @brief The bytes of one vertex: four 8-bit channels, R G B A
             */
            static inline constexpr std::size_t Stride = 4;

            /**
             * @brief A value for each channel, R G B A; ``std::nullopt`` for none
             */
            using Channels = std::array<std::optional<std::uint8_t>, 4>;

            /**
             * @brief Values for some channels of a set of vertices
             */
            struct Overwrite {
                std::vector<std::size_t> vertices;      //!< the vertices
                Channels values;                        //!< the value of each channel written, ``std::nullopt`` to keep the channel
            };

            /**
             * @brief
             @rst
             The vertices the triangles of some draws reach, each once, in ascending order
             @endrst
             *
             * @param indices The mesh's index list -- see :cpp:func:`IbFile::getIndices`
             * @param ranges Each draw's ``(index count, first index)``. A range past the list's end is cut at it
             *
             * @return The vertices
             */
            static std::vector<std::size_t> verticesOf(const std::vector<long long>& indices, const std::vector<std::pair<long long, long long>>& ranges);

            /**
             * @brief
             @rst
             For each channel, the value every one of 'vertices' holds in 'bytes' -- ``std::nullopt`` where two differ, or
             where no vertex is listed. A vertex past the buffer's end is skipped
             @endrst
             *
             * @param bytes The buffer, #Stride bytes a vertex
             * @param vertices The vertices
             *
             * @return The value of each channel
             */
            static Channels constantChannels(const std::vector<std::uint8_t>& bytes, const std::vector<std::size_t>& vertices);

            /**
             * @brief
             @rst
             For each channel, the value most of 'vertices' hold in 'bytes' (the lowest of a tie) -- ``std::nullopt`` when no
             vertex is listed. A vertex past the buffer's end is skipped
             @endrst
             *
             * @param bytes The buffer, #Stride bytes a vertex
             * @param vertices The vertices
             *
             * @return The value of each channel
             */
            static Channels commonChannels(const std::vector<std::uint8_t>& bytes, const std::vector<std::size_t>& vertices);

            /**
             * @brief
             @rst
             The channels where 'held' (a component's #constantChannels on its own character) and 'common' (the slot's
             #commonChannels on the other character) give the same value -- that value; ``std::nullopt`` elsewhere
             @endrst
             *
             * @param held The values one character holds
             * @param common The values the other mostly holds
             *
             * @return The agreed values
             */
            static Channels agreed(const Channels& held, const Channels& common);

            /**
             * @brief
             @rst
             A copy of 'bytes' with each overwrite's values written over its vertices -- or ``std::nullopt`` when no byte
             changes. A vertex past the buffer's end is skipped
             @endrst
             *
             * @param bytes The buffer, #Stride bytes a vertex
             * @param overwrites The overwrites, applied in order
             *
             * @return The changed buffer, or ``std::nullopt``
             */
            static std::optional<std::vector<std::uint8_t>> overwritten(const std::vector<std::uint8_t>& bytes, const std::vector<Overwrite>& overwrites);

            /**
             * @brief The bytes of the file at 'path', or ``std::nullopt`` when it cannot be read
             *
             * @param path The file
             */
            static std::optional<std::vector<std::uint8_t>> readBytes(const std::string& path);
    };
}

#endif
