/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "abstract.h"
#include "loco.h"
#include "swizzle.h"
#include "win.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <deque>
#include <new>
#include <optional>
#include <source_location>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <utility>
#include <vector>

class PointerIDTable;
class SavePartClass;
class SaveStreamClass;

// Where one Serialize_Bytes call put its bytes in a save, and the source line that made the call. When the value is
// part of a member that lists its own parts, such as a coordinate, Member names the line that saved that member;
// otherwise MemberFile is NULL.
struct SaveTraceEntry
{
	unsigned int Offset;
	char const * File;
	unsigned int Line;
	char const * MemberFile;
	unsigned int MemberLine;
};

/*
 * A pointer is worth swizzling only when the object it names announces a swizzle
 * identity as it loads. The two persistent roots do that; nothing else does.
 */
template<typename T>
concept SwizzleTarget = std::is_base_of_v<AbstractClass, std::remove_cv_t<T>>
	|| std::is_base_of_v<LocomotionClass, std::remove_cv_t<T>>;

template<typename T>
concept HasSerializeMember = requires(T & object, SaveStreamClass & stream) {
	object.Serialize(stream);
};

/*
 * A container takes the caller's source location, so that an unresolved pointer names
 * the member it belongs to rather than the loop inside the container.
 */
template<typename T>
concept HasSerializeMemberWhere = requires(T & object, SaveStreamClass & stream, std::source_location const & where) {
	object.Serialize(stream, where);
};


/*
 * This carries one object's members to and from a save game. The same Serialize call
 * reads or writes depending on the mode the stream was opened in, so a class describes
 * its members once and cannot drift between saving and loading.
 *
 * Two rules govern what may be handed to Serialize:
 *
 * A pointer must be serialized where it finally lives. The swizzle manager remembers
 * the address of the slot it has to patch, so a pointer routed through a temporary, or
 * held in storage that is reallocated afterwards, is fixed up over memory that no
 * longer belongs to the object.
 *
 * A union may travel as its raw image only while every alternative is trivially
 * copyable and free of pointers. One that gains a pointer has to be serialized arm by
 * arm, switched on whatever discriminates it.
 */
class SaveStreamClass
{
	public:
		enum ModeType {
			MODE_SAVE,
			MODE_LOAD
		};

		SaveStreamClass(std::vector<unsigned char> & buffer, ModeType mode);
		~SaveStreamClass(void) {End_Block();}
		SaveStreamClass(SaveStreamClass const &) = delete;
		SaveStreamClass & operator=(SaveStreamClass const &) = delete;

		// Makes a saving stream collect its bytes quickly, with room for that many before the buffer has to move. The
		// buffer carries spare bytes at its end until End_Block or the end of the stream. A trace or a visitor ends the block.
		void Begin_Block(std::size_t room);
		void End_Block(void);

		// Makes a saving stream number the pointers for that part of a save alone. The part's bytes are the stream's buffer.
		void Number_For_Part(SavePartClass & part, PointerIDTable & table) {Part = &part; PartTable = &table;}

		// The number a pointer is saved under. The caller writes it as the stream's next bytes. The pointer may be null.
		SwizzleIDType Number_Of(void const * pointer) {return(Part != nullptr ? Number_In_Part(pointer) : Swizzler.ID_Of(pointer));}

		bool Is_Saving(void) const {return(Mode == MODE_SAVE);}
		bool Is_Loading(void) const {return(Mode == MODE_LOAD);}

		/*
		 * The first stream failure freezes this object and every Serialize that follows
		 * does nothing, so a class lists its members without checking each one and the
		 * caller asks once whether the whole pass worked.
		 */
		bool Was_Error(void) const {return(Failed);}

		/*
		 * Stops the pass here. A container that reads back a length no honest save could
		 * have written calls this rather than sizing itself from it.
		 */
		void Fail(void);

		/*
		 * The version stamp of the save being read, or the one being written. A member
		 * added to a later format is serialized only when this reaches the version that
		 * introduced it.
		 */
		unsigned int Version(void) const {return(FormatVersion);}

		// The layout revision of the save being read, or of the one being written. A member that changed is read the old
		// way when a load finds an earlier revision.
		int Revision(void) const {return(FormatRevision);}

		/*
		 * Names the record this stream is carrying, so that a pointer which nothing
		 * answers for can be reported against the object that asked for it.
		 */
		void Set_Context(char const * ownertype, SwizzleIDType ownerid = 0)
		{
			OwnerType = ownertype;
			OwnerID = ownerid;
		}
		char const * Context_Type(void) const {return(OwnerType);}
		SwizzleIDType Context_ID(void) const {return(OwnerID);}

		/*
		 * Where the next byte goes or comes from, so a record can be framed by its length.
		 */
		unsigned int Offset(void) const {return(Put != nullptr ? (unsigned int)(Put - Buffer->data()) : Cursor);}

		/*
		 * Holds a load to one record while it is read, so that a member reading more than
		 * its record holds is refused rather than spending the bytes of the record after
		 * it. A record nested in another leaves the outer one bounded as it was.
		 */
		class BoundScope
		{
			public:
				BoundScope(SaveStreamClass & stream, unsigned int end)
					: Stream(stream), Previous(stream.Limit)
				{
					if (end <= Stream.Limit) {
						Stream.Limit = end;
					}
				}

				~BoundScope(void) {Stream.Limit = Previous;}

				BoundScope(BoundScope const &) = delete;
				BoundScope & operator=(BoundScope const &) = delete;

			private:
				SaveStreamClass & Stream;
				unsigned int Previous;
		};
		unsigned int Size(void) const {return(Put != nullptr ? Offset() : (unsigned int)Buffer->size());}

		/*
		 * Makes a saving stream hand every pointer to a game object to the visitor and
		 * write its address in place of a swizzle identity. Such an image compares two
		 * states of one object within a run and is never written to a file.
		 */
		typedef void (*PointerVisitor)(void * context, AbstractClass const * pointee, std::source_location const & where);
		void Visit_Pointers(PointerVisitor visitor, void * context)
		{
			End_Block();
			Visitor = visitor;
			VisitorContext = context;
		}
		bool Is_Inspecting(void) const {return(Visitor != nullptr);}
		void Overwrite_Bytes(unsigned int offset, void const * data, int length);

		void Serialize_Bytes(void * data, int length, std::source_location const & where = std::source_location::current())
		{
			// Only a block has room here, so a load, a failed stream and a negative length all go the checked way.
			if ((std::size_t)(PutEnd - Put) > (std::size_t)(unsigned int)length) {
				std::memcpy(Put, data, (std::size_t)(unsigned int)length);
				Put += length;
				return;
			}
			Serialize_Checked(data, length, where);
		}

		// While saving, each Serialize_Bytes call adds where its bytes start and the source line that asked for
		// them, so a byte of the save can be traced to the member it holds. NULL stops the trace.
		void Set_Trace(std::vector<SaveTraceEntry> * trace) {End_Block(); Trace = trace;}

		// A steady stream holds a snapshot of the game state that is compared and never loaded. A class leaves out of
		// it what follows the computer's clock and what belongs to the player's view (the map view, the radar, the
		// credit tab), so two snapshots of one game state are the same bytes whatever was drawn in between.
		void Set_Steady(bool steady) {Steady = steady;}
		bool Is_Steady(void) const {return(Steady);}

		// A shared stream holds only what every machine of a match must have alike, and is never loaded. What may differ
		// between them, such as the number of a sound, goes through Serialize_Local and is left out of it.
		void Set_Shared(bool shared) {Shared = shared;}

		template<typename T>
		void Serialize_Local(T & value, std::source_location const & where = std::source_location::current())
		{
			if (!Shared) {
				Serialize(value, where);
			}
		}

		/*
		 * Refuses a count that the bytes left in the stream could not hold, so a damaged
		 * count fails the load before anything is allocated for it. Nothing serializes
		 * an element in less than a byte.
		 */
		bool Fits(int count, std::size_t each)
		{
			if (Is_Loading()) {
				std::size_t const room = (std::size_t)(Limit - Cursor) / (each > 0 ? each : 1);
				if (count < 0 || (std::size_t)count > room) {
					Fail();
					return(false);
				}
			}
			return(true);
		}

		/*
		 * Sizes a container the count asked for, failing the pass rather than throwing when
		 * the process cannot hold it. A count within the bytes remaining still asks for that
		 * many elements, which is more memory than the stream itself occupies, and for a
		 * wide element more than the container itself will hold.
		 */
		template<typename C>
		bool Reserve(C & container, int count)
		{
			if (count < 0 || (std::size_t)count > container.max_size()) {
				Fail();
				return(false);
			}

			try {
				container.clear();
				container.resize((std::size_t)count);
			} catch (std::bad_alloc const &) {
				container.clear();
				Fail();
				return(false);
			}
			return(true);
		}

		/*
		 * Numbers and enumerations travel as their declared width.
		 */
		template<typename T> requires (std::is_arithmetic_v<T> || std::is_enum_v<T>)
		void Serialize(T & value, std::source_location const & where = std::source_location::current())
		{
			Serialize_Bytes(&value, sizeof(value), where);
		}

		// A pointer and the numbers after it, as if each were handed to Serialize in turn. In a block they share one check for
		// room, which counts for a group saved many thousand times.
		template<SwizzleTarget P, typename... T> requires ((std::is_arithmetic_v<T> || std::is_enum_v<T>) && ...)
		void Serialize_Group(P * & pointer, T &... values)
		{
			constexpr std::size_t length = (sizeof(SwizzleIDType) + ... + sizeof(T));
			if ((std::size_t)(PutEnd - Put) > length) {
				SwizzleIDType const id = pointer != nullptr ? Number_Of(pointer) : 0;
				unsigned char * to = Put;
				std::memcpy(to, &id, sizeof(id));
				to += sizeof(id);
				((std::memcpy(to, &values, sizeof(T)), to += sizeof(T)), ...);
				Put = to;
				return;
			}
			Serialize(pointer);
			(Serialize(values), ...);
		}

		/*
		 * A pointer travels as the identity the object it names announces on the way back
		 * in. Loading leaves the slot with the swizzle manager until the object says where
		 * it landed.
		 */
		template<SwizzleTarget T>
		void Serialize(T * & pointer, std::source_location const & where = std::source_location::current())
		{
			if (Visitor != nullptr) {
				std::uintptr_t address = (std::uintptr_t)pointer;
				Serialize_Bytes(&address, sizeof(address));
				if constexpr (std::is_base_of_v<AbstractClass, std::remove_cv_t<T>>) {
					Visitor(VisitorContext, pointer, where);
				}
				return;
			}

			SwizzleIDType id = Is_Loading() || pointer == nullptr ? 0 : Number_Of(pointer);
			Serialize_Bytes(&id, sizeof(id), where);

			if (Is_Loading() && !Was_Error()) {
				Swizzler.Swizzle((void **)&pointer, id, OwnerType, OwnerID, typeid(T).name(), where.file_name(), where.line());
			}
		}

		/*
		 * A pointer whose object may be missing from the save. A load that finds no such object
		 * leaves the slot empty instead of failing.
		 */
		template<SwizzleTarget T>
		void Serialize_Optional(T * & pointer, std::source_location const & where = std::source_location::current())
		{
			if (Visitor != nullptr || !Is_Loading()) {
				Serialize(pointer, where);
				return;
			}
			SwizzleIDType id = 0;
			Serialize_Bytes(&id, sizeof(id), where);
			if (!Was_Error()) {
				Swizzler.Swizzle((void **)&pointer, id, OwnerType, OwnerID, typeid(T).name(), where.file_name(), where.line(), true);
			}
		}

		/*
		 * Anything that describes its own members.
		 */
		template<typename T> requires (HasSerializeMember<T> && !HasSerializeMemberWhere<T>)
		void Serialize(T & object, std::source_location const & where = std::source_location::current())
		{
			bool const outermost = Trace != nullptr && MemberFile == nullptr;
			if (outermost) {
				MemberFile = where.file_name();
				MemberLine = where.line();
			}
			object.Serialize(*this);
			if (outermost) {
				MemberFile = nullptr;
			}
		}

		/*
		 * The same, for one that wants the call site to report its elements against.
		 */
		template<typename T> requires HasSerializeMemberWhere<T>
		void Serialize(T & object, std::source_location const & where = std::source_location::current())
		{
			object.Serialize(*this, where);
		}

		/*
		 * Arrays of a fixed size. Numbers go out in one block; anything else is
		 * serialized in place, one element at a time.
		 */
		template<typename T, int N>
		void Serialize(T (&array)[N], std::source_location const & where = std::source_location::current())
		{
			if constexpr (std::is_arithmetic_v<T> || std::is_enum_v<T>) {
				Serialize_Bytes(array, sizeof(array), where);
			} else {
				for (int index = 0; index < N; index++) {
					Serialize_Element(array[index], where);
				}
			}
		}

		// How much room a buffer keeps for its text is this build's business rather than
		// the file's, so only the text travels. The last byte stays the terminator, since
		// every reader of these buffers treats them as C strings. This claims every
		// char[N], so one holding bytes rather than text would be cut at its first zero.
		template<int N>
		void Serialize(char (&value)[N], std::source_location const & where = std::source_location::current())
		{
			int count = 0;

			if (Is_Saving()) {
				while (count < N - 1 && value[count] != '\0') {
					count++;
				}
			}

			Serialize(count, where);

			if (Is_Loading() && (count < 0 || count >= N)) {
				Fail();
				return;
			}

			if (count > 0) {
				Serialize_Bytes(value, count, where);
			}

			if (Is_Loading()) {
				for (int index = count; index < N; index++) {
					value[index] = '\0';
				}
			}
		}

		/*
		 * The standard library's fixed size array travels as the built in one does.
		 */
		template<typename T, std::size_t N>
		void Serialize(std::array<T, N> & value, std::source_location const & where = std::source_location::current())
		{
			if constexpr (std::is_arithmetic_v<T> || std::is_enum_v<T>) {
				if constexpr (N > 0) {
					Serialize_Bytes(value.data(), (int)(sizeof(T) * N), where);
				}
			} else {
				for (std::size_t index = 0; index < N; index++) {
					Serialize_Element(value[index], where);
				}
			}
		}

		/*
		 * A vector travels as its length followed by its elements. Loading sizes it in
		 * full before any element registers the slot address it occupies.
		 */
		template<typename T> requires (!std::is_same_v<T, bool>)
		void Serialize(std::vector<T> & value, std::source_location const & where = std::source_location::current())
		{
			int count = (int)value.size();
			Serialize(count, where);

			if (Is_Loading()) {
				if (!Fits(count, (std::is_arithmetic_v<T> || std::is_enum_v<T>) ? sizeof(T) : 1)) {
					return;
				}
				if (!Reserve(value, count)) {
					return;
				}
			}

			if constexpr (std::is_arithmetic_v<T> || std::is_enum_v<T>) {
				if (count > 0) {
					Serialize_Bytes(value.data(), (int)(sizeof(T) * count), where);
				}
			} else {
				for (int index = 0; index < count; index++) {
					Serialize_Element(value[index], where);
				}
			}
		}

		/*
		 * An optional value is a flag followed by the value itself when there is one.
		 */
		template<typename T>
		void Serialize(std::optional<T> & value, std::source_location const & where = std::source_location::current())
		{
			bool present = value.has_value();
			Serialize(present);

			if (Is_Loading()) {
				value.reset();
				if (present) {
					value.emplace();
				}
			}

			if (present) {
				Serialize_Element(*value, where);
			}
		}

		/*
		 * A deque travels as a vector does, and is the safest of these to keep pointers
		 * in, since adding to either end leaves the elements already in it where they are.
		 */
		template<typename T>
		void Serialize(std::deque<T> & value, std::source_location const & where = std::source_location::current())
		{
			int count = (int)value.size();
			Serialize(count);

			if (Is_Loading()) {
				if (!Fits(count, 1)) {
					return;
				}
				if (!Reserve(value, count)) {
					return;
				}
			}

			for (int index = 0; index < count; index++) {
				Serialize_Element(value[index], where);
			}
		}

		/*
		 * A vector of bool holds its elements packed and hands out a proxy rather than an
		 * element, so each one is unpacked into an ordinary variable for the trip and put
		 * back afterwards. Assigning it back is harmless while saving.
		 */
		void Serialize(std::vector<bool> & value)
		{
			int count = (int)value.size();
			Serialize(count);

			if (Is_Loading()) {
				if (!Fits(count, 1) || !Reserve(value, count)) {
					return;
				}
			}

			for (int index = 0; index < count; index++) {
				bool element = value[(std::size_t)index];
				Serialize(element);
				value[(std::size_t)index] = element;
			}
		}

		/*
		 * A string travels as its length followed by its characters.
		 */
		void Serialize(std::string & value)
		{
			int count = (int)value.size();
			Serialize(count);

			if (Is_Loading()) {
				if (!Fits(count, 1) || !Reserve(value, count)) {
					return;
				}
			}

			if (count > 0) {
				Serialize_Bytes(value.data(), count);
			}
		}

		/*
		 * A pair travels as its two halves, in order.
		 */
		template<typename A, typename B>
		void Serialize(std::pair<A, B> & value, std::source_location const & where = std::source_location::current())
		{
			Serialize_Element(value.first, where);
			Serialize_Element(value.second, where);
		}

	private:
		/*
		 * One element of a container, handed the owning call site if it can take one --
		 * a container nested inside another included.
		 */
		template<typename T>
		void Serialize_Element(T & element, std::source_location const & where)
		{
			if constexpr (requires { Serialize(element, where); }) {
				Serialize(element, where);
			} else {
				Serialize(element);
			}
		}

		SwizzleIDType Number_In_Part(void const * pointer);
		void Serialize_Checked(void * data, int length, std::source_location const & where);

		// Where the next byte of a block goes and where the room for it ends; both null outside a block, and equal once the
		// stream has failed.
		unsigned char * Put = nullptr;
		unsigned char * PutEnd = nullptr;

		std::vector<unsigned char> * Buffer;
		std::vector<SaveTraceEntry> * Trace = nullptr;

		// While tracing, the line that is saving a member that lists its own parts.
		char const * MemberFile = nullptr;
		unsigned int MemberLine = 0;
		bool Steady = false;
		bool Shared = false;
		unsigned int Cursor;

		// A read is judged against the record being loaded rather than the whole stream.
		unsigned int Limit;
		ModeType Mode;
		bool Failed;
		unsigned int FormatVersion;
		int FormatRevision;

		/*
		 * The record this stream is carrying, named for the swizzle manager's report.
		 * Nothing on the save side needs it.
		 */
		char const * OwnerType;
		SwizzleIDType OwnerID;

		PointerVisitor Visitor = nullptr;
		void * VisitorContext = nullptr;

		// The part of a save this stream collects, and the numbers of its pointers. NULL for a save collected in one pass.
		SavePartClass * Part = nullptr;
		PointerIDTable * PartTable = nullptr;
};


/*
 * A bit field has no address to hand out, so its value makes the trip in an ordinary
 * variable. Assigning it back is harmless while saving.
 */
#define SERIALIZE_BIT(stream, field) \
	do { \
		bool serialize_bit = ((field) != 0); \
		(stream).Serialize(serialize_bit); \
		(field) = serialize_bit; \
	} while (false)


/*
 * The version stamp of the save game currently being read, left here by the load as a
 * whole so every stream built during it reports the same version.
 */
extern unsigned int LoadedSaveVersion;

// The layout revision of that save, kept the same way (SaveVersionInfo::REVISION).
extern int LoadedSaveRevision;
