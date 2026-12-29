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

/* $Header: /CounterStrike/MSGLIST.H 2     3/04/97 2:53p Joe_bostic $ */
/***************************************************************************
 **   C O N F I D E N T I A L --- W E S T W O O D    S T U D I O S        **
 *                                                                         *
 *                 Project Name : Command & Conquer                        *
 *                                                                         *
 *                    File Name : MSGLIST.H                                *
 *                                                                         *
 *                   Programmer : Bill R. Randolph                         *
 *                                                                         *
 *                   Start Date : 05/22/95                                 *
 *                                                                         *
 *                  Last Update : May 22, 1995 [BRR]                       *
 *                                                                         *
 * Initializing:                                                           *
 *   Call Init(), giving it the coords of the upper-left corner to display *
 *   the messages, the coordinates to display the editable message, max #  *
 *   messages allowed, max # chars per message, and the pixel height of    *
 *   the font.  MaxChars should be less than or equal to the define        *
 *   MAX_MESSAGE_LENGTH.                                                   *
 *                                                                         *
 * Displaying a message:                                                   *
 *   Call Add_Message(); the buffer you pass in is copied into a static    *
 *   buffer in this class.  Each message is given a timeout; after this    *
 *   time, the message is removed from the displayed list.                 *
 *   Each message also has a 2-byte ID, which can be used to identify the
 *   sender.
 *                                                                         *
 * Editing a message:                                                      *
 *   Call Add_Edit(), giving it the color & style to print in.  An         *
 *   optional "To xxx" prefix is allowed.  The edit message can appear in  *
 *   the message list itself (it's placed first), or at a separate screen  *
 *   location, depending on the values passed to Init().                   *
 *                                                                         *
 * Updating messages:                                                      *
 *   The Input() routine passes new keys to the editable message; this     *
 *   routine's return code tells the app whether to redraw the messages,   *
 *   and whether to send it the edit message.  As the user types           *
 *   characters into the edit field, if he overflows the max storage       *
 *   for the edit field, the field is parsed & the first few words         *
 *   removed; these words are put into the Overflow buffer, and the app    *
 *   is told so; the app should send this buffer across to the destination.*
 *                                                                         *
 * - MessageList is a gadget list of all current messages                  *
 * - MessageX & Y are the upper left corner of the 1st message             *
 * - MaxMessages is the max # of messages allowed, including the editable  *
 *   message; 0 = no limit.                                                *
 * - MaxChars is the max # of chars allowed per message                    *
 * - Height is the pixel height of a single line                           *
 * - EditLabel points to the textmessage gadget for the current editable   *
 *   field.  EditBuf points to the char buffer being edited.  EditInitPos  *
 *   & EditCurPos define buffer index positions.                           *
 * - EditSendAddress is the IPX Address to send the message to when RETURN *
 *   is pressed.                                                           *
 *                                                                         *
 * The low word in the UserData field in the TextLabelClass tells what the *
 * timeout for each message is (0 = none); the high byte of the UserData   *
 * field is used for the text message ID.                                  *
 * When a message's timeout expires, it's deleted.  When a new message     *
 * is added, the top message is deleted if MPlayerMaxMessages is exceeded. *
 *                                                                         *
 * The Edit-able message is never deleted until ESC or RETURN is pressed.  *
 *                                                                         *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */
#pragma once

#include "keyboard.h"

#include "house.hh"

#include "dialog.hh"

#include <string>
#include <vector>

//***************************************************************************
// Defines
//***************************************************************************
//---------------------------------------------------------------------------
// Max length of inter-player message buffers.  Messages.Init() should specify
// a value <= this.  For editing messages, the "to" field length is added to
// this length to generate the entire editable message length.  For displayed
// messages, a "From" prefix length should be added to this value to generate
// the entire max displayable message length.
//---------------------------------------------------------------------------
#define	MAX_MESSAGE_LENGTH		222 + 2

// Room beside the text for a "To <name>:" prefix or a sender tagged with a recipient.
#define	MAX_MESSAGE_PREFIX		(2 * HOUSE_NAME_MAX + 32)

//---------------------------------------------------------------------------
// Max # of allowed messages at one time
//---------------------------------------------------------------------------
#define	MAX_NUM_MESSAGES			14

//***************************************************************************
// Forward declarations
//***************************************************************************
class TextLabelClass;

// One line of the list as it shows now: the text, the scheme it prints in, and whether it is the line being typed.
struct MessageLineType
{
	std::string Text;
	int Color = 0;
	bool Edit = false;

	bool operator==(MessageLineType const &) const = default;
};

//***************************************************************************
// Class declaration
//***************************************************************************
class MessageListClass {
	public:
		//.....................................................................
		// Constructor/Destructor
		//.....................................................................
		MessageListClass (void);
		~MessageListClass (void);

		//.....................................................................
		// Initialization
		//.....................................................................
		void Init (int x, int y, int max_msg, int maxchars, int height,
			int edit_x, int edit_y, bool overflow_on, int over_start,
			int over_end, int width = 640);
		void Clear(void);
		TextLabelClass * Add_Message (char const * name, int id, char const * txt,
			int color, TextPrintType style, int timeout);
		int Concat_Message (char const * name, int id, char const * txt, int timeout);

		//.....................................................................
		// Message access utility routines
		//.....................................................................
		char * Get_Message (int id);
		TextLabelClass * Get_Label (int id);

		// Rewrites a message already on the list rather than adding a second one.
		bool Replace_Message (int id, int new_id, char const * txt, int timeout);

		//.....................................................................
		// Message-editing support routines
		//.....................................................................
		TextLabelClass * Add_Edit(int color, TextPrintType style,
			char *to, char cursor = 0, int width = 640);
		void Remove_Edit (void);
		char * Get_Edit_Buf (void);
		char * Get_Overflow_Buf (void) {return(OverflowBuf);}
		void Clear_Overflow_Buf (void) {OverflowBuf[0] = 0;}
		int Is_Edit(void) {return(IsEdit);}

		// Everything the picture of the list depends on as one string, or an empty one while a line is being typed,
		// there is no message or the picture is not plain lines of text.
		std::string Picture_Key(void);

		// The rectangle the plain lines of the list print in, with a small margin for the shadow.
		Rect Picture_Area(void) const;
		void Set_Edit_Color(int color);

		//.....................................................................
		// Maintenance routines
		//.....................................................................
		int Manage (void);
		int Input (KeyNumType &input);
		void Draw(void);
		int Num_Messages(void);

		// The lines the list shows, from the top: the line being typed first, with its cursor character when it is
		// drawn, then the messages in their order. The HUD's messages document shows these lines.
		std::vector<MessageLineType> Display_Lines(void);
		int Bottom_Y(void);
		// The left edge of the message text this frame: the stock edge, or right of the superweapon column while it is drawn.
		int Text_Left(void);
		// The rightmost pixel the message text would reach if drawn unclipped, and the rightmost pixel a line may reach.
		int Text_Right(void);
		int Text_Limit(void);
		void Set_Width(int width);
		void Set_Edit_Focus(void);
		bool Has_Edit_Focus(void);

	private:

		//.....................................................................
		// Message parsing
		//.....................................................................
		int Trim_Message(char *dest, char *src, int min_chars, int max_chars,
			int scandir);

		//.....................................................................
		// Compute the y-coord of the message list
		//.....................................................................
		void Compute_Y(void);

		// The width a line may take beside the superweapon column, and the move of the labels to Text_Left().
		int Line_Width(void);
		void Place_Labels(void);
		static constexpr int MIN_LINE_WIDTH = 96;
		// Splits the lines wider than the width into new lines, while a message buffer is free.
		void Rewrap_Labels(int width);
		int Free_Buffer(void);

		//.....................................................................
		// Private Data
		//.....................................................................
		TextLabelClass * MessageList;   // list of messages
		int MessageX;                   // x-coord of upper-left
		int MessageY;                   // y-coord of upper-left
		int MaxMessages;                // max messages allowed
		int MaxChars;                   // max allowed chars per message
		int Height;                     // height in pixels

		//.....................................................................
		// Data for the edit field: the edit field will either appear at
		// exact coordinates specified by the application, or it will appear
		// vertically above the other messages.
		//.....................................................................
		bool EnableOverflow;                            // 1 = enable overflow feature
		bool IsEdit;                                    // 1 = there's an edit field
		bool AdjustEdit;                                // 1 = edit field appears over msgs
		int EditX;                                      // x-coord of edit field
		int EditY;                                      // y-coord of edit field
		TextLabelClass *EditLabel;                      // ptr to current edit label
		char EditBuf[MAX_MESSAGE_LENGTH + MAX_MESSAGE_PREFIX];      // buffer for editable message
		char OverflowBuf[MAX_MESSAGE_LENGTH + MAX_MESSAGE_PREFIX];  // overflow area
		int EditCurPos;                                 // current edit position
		int EditInitPos;                                // initial edit position
		char CursorChar;                                // character to use a cursor
		int OverflowStart;                              // 1st index for overflow trimming
		int OverflowEnd;                                // last index for overflow trimming
		int Width;                                      // Maximum width in pixels of editable string

		//.....................................................................
		// Buffers provided for messages.  They must be long enough for
		// both the message, and for the "To" prefix on edited messages, or
		// the "Name:" prefix on received messages.
		//.....................................................................
		char MessageBuffers[MAX_NUM_MESSAGES][MAX_MESSAGE_LENGTH + MAX_MESSAGE_PREFIX];
		char BufferAvail[MAX_NUM_MESSAGES];
};

/**************************** end of msglist.h *****************************/
