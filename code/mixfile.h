/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

/* $Header: /CounterStrike/MIXFILE.H 1     3/03/97 10:25a Joe_bostic $ */

#pragma once


#include "buff.h"
#include "listnode.h"

#include <cstdlib>
#include <memory>
#include <unordered_map>
#include <vector>

class PKey;

class MixFileClass : public Node<MixFileClass *>
{
	public:
		char const * Filename;			// Filename of mixfile.


		MixFileClass(char const *filename, PKey const * key);
		virtual ~MixFileClass(void);

		static bool Free(char const *filename);
		void Free(void);
		bool Cache(Buffer const * buffer = NULL);
		static bool Cache(char const *filename, Buffer const * buffer=NULL);
		static bool Offset(char const *filename, void ** realptr = 0, MixFileClass ** mixfile = 0, int * offset = 0, int * size = 0);
		static void const * Retrieve(char const *filename);

		// A number that changes whenever a name's Retrieve may give another answer: an archive was attached, removed,
		// cached or freed, or its members were made resident. A caller that keeps answers compares it.
		static unsigned Retrieve_Generation(void) {return(RetrieveGeneration);}

		/*
		**	The mixfiles the game has attached, in the order they were attached, for a check that reads
		**	every member. The walk ends with NULL.
		*/
		static MixFileClass * First_Attached(void) {MixFileClass * first = List.First(); return(first->Is_Valid() ? first : NULL);}
		MixFileClass * Next_Attached(void) {MixFileClass * next = Next(); return(next->Is_Valid() ? next : NULL);}
		int Member_Count(void) const {return(Count);}
		bool Member_Size(char const * filename, int * size) const;

		// Reads a member of this archive alone, whichever other archive holds a member of the same name. The count -1 reads to the
		// end of the member. Returns false when the member is not here or the range does not lie inside it.
		bool Read_Member(char const * filename, std::vector<unsigned char> & bytes, int start = 0, int count = -1) const;

		// Maps size bytes at position, an offset in the archive's file on disk, as a copy-on-write view of that file, and
		// returns them, with the view to give Unmap_View in view. Returns NULL when the file cannot be mapped.
		void const * Map_View(int position, int size, void ** view);
		static void Unmap_View(void * view);

		// Makes Retrieve of a member of this archive return memory even though the archive is not
		// cached: the member is read from the file on its first Retrieve and kept until the
		// archive is destroyed. Meant for archives too big to cache whole.
		void Set_Resident_Members(bool resident) {ResidentMembers = resident; RetrieveGeneration++;}
		bool Has_Resident_Members(void) const {return(ResidentMembers);}

		// Keeps the resident members as copies instead of views of the file, so that the file can be replaced or deleted
		// while the archive exists.
		void Set_Copied_Members(bool copied) {CopiedMembers = copied;}

		// Takes the archive out of the search without freeing it, so that what was fetched from it stays valid, and puts it
		// back at the end of the search. An archive whose file could not be read is never searched and stays out.
		bool Is_Attached(void) const {return(Is_Valid());}
		void Detach(void) {Unlink(); RetrieveGeneration++;}
		void Attach_Last(void) {if (HeaderBuffer != NULL) {List.Add_Tail(this); RetrieveGeneration++;}}

		struct SubBlock {
			int CRC;				// CRC code for embedded file.
			int Offset;			// Offset from start of data section.
			int Size;				// Size of data subfile.

			int operator < (const SubBlock & two) const {return(CRC < two.CRC);};
			int operator > (const SubBlock & two) const {return(CRC > two.CRC);};
			int operator == (const SubBlock & two) const {return(CRC == two.CRC);};
		};
		static_assert(sizeof(SubBlock) == 12, "a MIX directory entry is 12 bytes on disk");

	private:
		static unsigned RetrieveGeneration;
		static MixFileClass * Finder(char const * filename);
		void const * Resident_Member(int position, int size);
		int Offset(int crc, int * size = 0) const;
		SubBlock const * Find_Block(char const * filename) const;
		bool Read_Range(int offset, void * bytes, int count) const;

		/*
		**	If this mixfile has an attached message digest, then this flag
		**	will be true. The digest is checked only when the mixfile is
		**	cached.
		*/
		bool IsDigest;

		/*
		**	If the header to this mixfile has been encrypted, then this flag
		**	will be true. Although the header of the mixfile may be encrypted,
		**	the attached data files are not.
		*/
		bool IsEncrypted;

		/*
		**	If the cached memory block was allocated by this routine, then this
		**	flag will be true.
		*/
		bool IsAllocated;

		/*
		**	This is the initial file header. It tells how many files are embedded
		**	within this mixfile and the total size of all embedded files.
		*/
		#pragma pack(1)
		struct FileHeader {
			short	count;
			int	size;
		};
		static_assert(sizeof(FileHeader) == 6, "the MIX header is 6 bytes on disk");
		#pragma pack()

		/*
		**	The number of files within the mixfile.
		*/
		int Count;

		/*
		**	This is the total size of all the data file embedded within the mixfile.
		**	It does not include the header or digest bytes.
		*/
		int DataSize;

		/*
		**	Start of raw data in within the mixfile.
		*/
		int DataStart;

		/*
		**	Points to the file header control block array. Each file in the mixfile will
		**	have an entry in this table. The entries are sorted by their (signed) CRC value.
		*/
		SubBlock * HeaderBuffer;

		/*
		**	If the mixfile has been cached, then this points to the cached data.
		*/
		void * Data;						// Pointer to raw data.

		// A member kept in memory by Resident_Member: a copy, or a copy-on-write view of the archive file.
		class ResidentMemberClass
		{
			public:
				ResidentMemberClass(void) = default;
				ResidentMemberClass(ResidentMemberClass && other) noexcept;
				ResidentMemberClass & operator=(ResidentMemberClass &&) = delete;
				~ResidentMemberClass(void);

				std::unique_ptr<char[]> Copy;
				void * View = NULL;
				char const * Bytes = NULL;
		};

		bool Map_Member(int position, int size, ResidentMemberClass & member);

		bool ResidentMembers = false;
		bool CopiedMembers = false;
		std::unordered_map<int, ResidentMemberClass> Members;

		// The archive file's mapping, made on the first Resident_Member call; MappingFailed once it could not be made.
		void * Mapping = NULL;
		bool MappingFailed = false;

		static ::List<MixFileClass *> List;
};
