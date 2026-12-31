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

/* $Header: /CounterStrike/MSGLIST.CPP 2     3/04/97 2:52p Joe_bostic $ */
/***************************************************************************
 **   C O N F I D E N T I A L --- W E S T W O O D    S T U D I O S        **
 *                                                                         *
 *                 Project Name : Command & Conquer                        *
 *                                                                         *
 *                    File Name : MSGLIST.CPP                              *
 *                                                                         *
 *                   Programmer : Bill R. Randolph                         *
 *                                                                         *
 *                   Start Date : 05/22/95                                 *
 *                                                                         *
 *                  Last Update : March 4, 1997 [JLB]                      *
 *                                                                         *
 *-------------------------------------------------------------------------*
 * Functions:                                                              *
 *   MessageListClass::MessageListClass -- constructor                     *
 *   MessageListClass::~MessageListClass -- destructor                     *
 *   MessageListClass::Init -- Inits message system, sets options          *
 *   MessageListClass::Add_Message -- displays the given message           *
 *   MessageListClass::Get_Message -- retrieves given message              *
 *   MessageListClass::Get_Label -- retrieves given text label             *
 *   MessageListClass::Concat_Message -- concats the given message         *
 *   MessageListClass::Add_Edit -- Adds editable string to message list    *
 *   MessageListClass::Remove_Edit -- removes the edit field               *
 *   MessageListClass::Get_Edit_Buf -- gets edit buffer                    *
 *   MessageListClass::Set_Edit_Color -- sets color of edit gizmo          *
 *   MessageListClass::Manage -- Manages multiplayer messages              *
 *   MessageListClass::Input -- Handles input for sending messages         *
 *   MessageListClass::Draw -- Draws the messages                          *
 *   MessageListClass::Num_Messages -- returns # messages in the list      *
 *   MessageListClass::Set_Width -- sets allowable width of messages       *
 *   MessageListClass::Trim_Message -- trims chars off start of message    *
 *   MessageListClass::Compute_Y -- recomputes y-coord for all messages    *
 *   MessageListClass::Reset -- Reset so no messages are visible.          *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */
#include "always.h"

#include "msglist.h"

#include "_keyboar.h"
#include "_rules.h"
#include "_surface.h"
#include "_timer.h"
#include "_uicontrol.h"
#include "_xmouse.h"
#include "convert.h"
#include "dbgprint.h"
#include "dialog.h"
#include "font.h"
#include "goptions.h"
#include "hud.h"
#include "hudlayout.h"
#include "keyboard.h"
#include "lightcon.h"
#include "msgwrap.h"
#include "rules.h"
#include "scheme.h"
#include "superbar.h"
#include "surface.h"
#include "txtlabel.h"
#include "uicontrol.h"
#include "ui/hud/uihud.h"
#include "utf8.h"
#include "vector.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <vector>


/**************************** Globals **************************************/


// The width a character takes in the list as it is shown: in the message document while that is up, whose letters are wider
// than those of the game's font, else in the font given.
static double Shown_Char_Width(FontClass const * font, char32_t code)
{
	float const document = UI_Hud_Message_Char_Width(code);
	return(document > 0.0f ? document : font->Char_Pixel_Width(code));
}


static int Shown_Width(FontClass const * font, char const * text)
{
	if (UI_Hud_Message_Char_Width(U' ') <= 0.0f) {
		return(font->String_Pixel_Width(text));
	}
	double width = 0;
	while (*text != '\0') {
		width += Shown_Char_Width(font, UTF8::Decode(text));
	}
	return((int)std::ceil(width));
}


/************************************************************************** *
 * MessageListClass::MessageListClass -- constructor                        *
 *                                                                          *
 * INPUT:                                                                   *
 *    x,y         coord of upper-left of top message                        *
 *    max_msg      max messages allowed, including edit message             *
 *                                                                          *
 * OUTPUT:                                                                  *
 *    none.                                                                 *
 *                                                                          *
 * WARNINGS:                                                                *
 *    none.                                                                 *
 *                                                                          *
 * HISTORY:                                                                 *
 *   05/21/1995 BRR : Created.                                              *
 *=========================================================================*/
MessageListClass::MessageListClass(void)
{
	int i;

	//------------------------------------------------------------------------
	// Init all data members
	//------------------------------------------------------------------------
	MessageList = 0;
	MessageX = 0;
	MessageY = 0;
	MaxMessages = 0;
	MaxChars = 0;
	Height = 0;

	EnableOverflow = 0;
	IsEdit = 0;
	AdjustEdit = 0;
	EditX = 0;
	EditY = 0;
	EditLabel = 0;
	EditCurPos = 0;
	EditInitPos = 0;
	CursorChar = 0;
	OverflowStart = 0;
	OverflowEnd = 0;
	Width = 0;

	EditBuf[0] = 0;
	OverflowBuf[0] = 0;

	for (i = 0; i < MAX_NUM_MESSAGES; i++) {
		BufferAvail[i] = 1;
	}

}	// end of MessageListClass


/***************************************************************************
 * MessageListClass::~MessageListClass -- destructor                       *
 *                                                                         *
 * INPUT:                                                                  *
 *    x,y         coord of upper-left of top message                       *
 *    max_msg      max messages allowed, including edit message            *
 *                                                                         *
 * OUTPUT:                                                                 *
 *    none.                                                                *
 *                                                                         *
 * WARNINGS:                                                               *
 *    none.                                                                *
 *                                                                         *
 * HISTORY:                                                                *
 *   05/21/1995 BRR : Created.                                             *
 *=========================================================================*/
MessageListClass::~MessageListClass(void)
{
	Init(0,0,0,0,0,0,0,0,0,0);

}	// end of ~MessageListClass


/***************************************************************************
 * MessageListClass::Init -- Inits message system, sets options            *
 *                                                                         *
 * INPUT:                                                                  *
 *    x,y            coord of upper-left of top message                    *
 *    max_msg         max messages allowed, NOT including edit message     *
 *    maxchars         max # characters allowed per message                *
 *      height         pixel height of a line of text                      *
 *      edit_x         x-coord of edit field; -1 = put at the top of the   *
 *                     other messages                                      *
 *      edit_y         y-coord of edit field; -1 = put at the top of the   *
 *                     other messages                                      *
 *      overflow_on      true = enable the overflow typing feature         *
 *      over_start      start index for overflow processing                *
 *      over_end         end index for overflow processing                 *
 *     width          pixel width of message buffer                        *
 *                                                                         *
 * OUTPUT:                                                                 *
 *    none.                                                                *
 *                                                                         *
 * WARNINGS:                                                               *
 *    none.                                                                *
 *                                                                         *
 * HISTORY:                                                                *
 *   05/21/1995 BRR : Created.                                             *
 *=========================================================================*/
void MessageListClass::Init(int x, int y, int max_msg, int maxchars,
	int height, int edit_x, int edit_y, bool overflow_on, int over_start,
	int over_end, int width)
{
	Width = width - 8;
	DebugString("MessageListClass::Init(Width: %d)\n", Width);

	Clear();

	//------------------------------------------------------------------------
	// Init variables
	//------------------------------------------------------------------------
	MessageList = 0;
	MessageX = x;
	MessageY = y;

	MaxMessages = max_msg;
	if (MaxMessages > MAX_NUM_MESSAGES)
		MaxMessages = MAX_NUM_MESSAGES;

	MaxChars = maxchars;
	if (MaxChars > MAX_MESSAGE_LENGTH)
		MaxChars = MAX_MESSAGE_LENGTH;

	Height = height;

	//------------------------------------------------------------------------
	// Init the edit field variables.  If edit_x or edit_y is -1, place the
	// edit field above the other messages; otherwise, place it at the desired
	// coords.
	//------------------------------------------------------------------------
	EnableOverflow = overflow_on;
	IsEdit = 0;
	if (edit_x == -1 || edit_y == -1) {
		AdjustEdit = 1;
		EditX = x;
		EditY = y;
	}
	else {
		AdjustEdit = 0;
		EditX = edit_x;
		EditY = edit_y;
	}
	EditLabel = 0;
	EditBuf[0] = 0;
	OverflowBuf[0] = 0;
	EditCurPos = 0;
	EditInitPos = 0;
	CursorChar = 0;

	//------------------------------------------------------------------------
	// Init the overflow processing indices
	//------------------------------------------------------------------------
	OverflowStart = over_start;
	OverflowEnd = over_end;
	if (OverflowEnd >= MaxChars) {
		OverflowEnd = MaxChars - 1;
	}
	if (OverflowStart >= OverflowEnd) {
		OverflowStart = OverflowEnd - 1;
	}

}	// end of Init


/// <summary>
/// Removes every message and the line being typed. The place, sizes and limits Init gave the list stay.
/// </summary>
void MessageListClass::Clear(void)
{
	Remove_Edit();
	while (MessageList) {
		TextLabelClass * label = MessageList;
		MessageList = (TextLabelClass *)label->Remove();
		delete label;
	}
	for (int i = 0; i < MAX_NUM_MESSAGES; i++) {
		BufferAvail[i] = 1;
	}
}


/***************************************************************************
 * MessageListClass::Add_Message -- displays the given message             *
 *                                                                         *
 * INPUT:                                                                  *
 *      name         name of sender, NULL = none                           *
 *      id            numerical ID for this message                        *
 *    txt         text to display                                          *
 *    color       color to draw text in                                    *
 *    style       style to use                                             *
 *    timeout     # of ticks the thing is supposed to last (-1 = forever)  *
 *                                                                         *
 * OUTPUT:                                                                 *
 *    ptr to new TextLabelClass object.                                    *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   05/05/1995 BRR : Created.                                             *
 *   10/16/1996 JLB : Audio feedback added.                                *
 *=========================================================================*/
TextLabelClass * MessageListClass::Add_Message(char const * name, int id, char const * txt,
	int color, TextPrintType style, int timeout)
{
	if (!txt) {
		return(NULL);
	}
	FontClass *font = Font_From_TPF(style);
	if (!font) {
		return(NULL);
	}

	TextLabelClass * txtlabel = NULL;
	int i;
	int found;
	char message[MAX_MESSAGE_LENGTH + MAX_MESSAGE_PREFIX];
	//char temp[MAX_MESSAGE_LENGTH + 30];

	// The text has to fit beside the name it is shown with.
	int room = (int)sizeof(message) - (name != NULL ? (int)strlen(name) + 2 : 0);
	if (room < 2) {
		return(NULL);
	}

	if ((int)strlen(txt) + 1 > room) {

		int _len = 0;
		int _width = 0;

		while (_len < room - 2) {
			if (_width > Width) {
				break;
			}
			if (txt[_len] == '\n' || txt[_len] == '\0') {
				break;
			}
			int length;
			char32_t code = UTF8::Peek(txt + _len, length);
			if (_len + length > room - 2) {
				break;
			}
			_width += font->Char_Pixel_Width(code);
			_len += length;
		}

		int _olen = _len;

		while (_len > 0) {
			if (txt[_len] == ' ') {
				break;
			}
			_len--;
		}

		if (_len == 0) {
			_len = _olen;
			while (_len > 0) {
				if (_width <= Width) {
					break;
				}
				_width -= font->Char_Pixel_Width(UTF8::Peek(txt + _len));
				_len = (int)(UTF8::Previous(txt, txt + _len) - txt);

			}
		}

		strncpy(message, txt, _len);
		message[_len] = '\0';
		Add_Message(name, id, message, color, style, timeout);

		if (txt[_len] > '\0' && txt[_len] <= ' ') {
			_len++;
		}

		char const * msg = txt +_len;
		if (strlen(msg)) {
			return(Add_Message(NULL, id, msg, color, style, timeout));
		}

		return(NULL);
	}

	//------------------------------------------------------------------------
	// Combine the name & message text, if there's a name given
	//------------------------------------------------------------------------
	if (name) {
		snprintf(message, sizeof(message), "%s: %s", name, txt);
	} else {
		snprintf(message, sizeof(message), "%s", txt);
	}

	// A line wider than the list keeps what fits, and the rest is added below it.
	std::size_t const prefix = name != NULL ? strlen(name) + 2 : 0;
	std::string rest;
	bool rest_has_name = true;
	if (Shown_Width(font, message) > Line_Width()) {
		MessageBreakType const wrap = Message_Line_Break(message, prefix, Line_Width(), [font](char32_t code) {
			return(Shown_Char_Width(font, code));
		});
		rest = message + wrap.Next;
		rest_has_name = wrap.Next > prefix;
		message[wrap.Length] = '\0';
	}

	//------------------------------------------------------------------------
	// Remove the top-most message if we're about to exceed the max allowed
	//------------------------------------------------------------------------
	if ( (MaxMessages > 0) && ((Num_Messages() + 1) > MaxMessages)) {
		txtlabel = MessageList;

		if (txtlabel==NULL)
			return(NULL);

		//.....................................................................
		//	Remove this message from the list; mark its buffer as being available.
		//.....................................................................
		MessageList = (TextLabelClass *)txtlabel->Remove();
		for (i = 0; i < MAX_NUM_MESSAGES; i++) {
			if (txtlabel->Text == MessageBuffers[i])
				BufferAvail[i] = 1;
		}
		delete txtlabel;
	}

	//------------------------------------------------------------------------
	// Create the message
	//------------------------------------------------------------------------
	txtlabel = new TextLabelClass (message, MessageX, MessageY,
		color, style);
	if (timeout==-1) {
		txtlabel->UserData1 = 0;
	}
	else {
		txtlabel->UserData1 = TickCount + timeout;
	}
	txtlabel->UserData2 = id;

	//------------------------------------------------------------------------
	// Find a buffer to store our message in; if there are none, don't add the
	// message.
	//------------------------------------------------------------------------
	found = 0;
	for (i = 0; i < MAX_NUM_MESSAGES; i++) {
		if (BufferAvail[i]) {
			BufferAvail[i] = 0;
			memset (MessageBuffers[i],0,sizeof(MessageBuffers[i]));
			strcpy (MessageBuffers[i],message);
			txtlabel->Text = MessageBuffers[i];
			found = 1;
			break;
		}
	}
	if (!found) {
		delete txtlabel;
		return(NULL);
	}

	Sound_Effect(Rule->IncomingMessage);

	//------------------------------------------------------------------------
	// Attach the message to our list
	//------------------------------------------------------------------------
	if (MessageList) {
		txtlabel->Add_Tail (*MessageList);
	}
	else {
		MessageList = txtlabel;
	}

	//------------------------------------------------------------------------
	// Recompute all messages' y-coordinate values
	//------------------------------------------------------------------------
	Compute_Y();

	if (!rest.empty()) {
		Add_Message(rest_has_name ? name : NULL, id, rest.c_str(), color, style, timeout);
	}

	return(txtlabel);

}	// end of Add_Message


/***************************************************************************
 * MessageListClass::Get_Message -- retrieves given message                *
 *                                                                         *
 * INPUT:                                                                  *
 *      id         ID of message to get                                    *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      ptr to message text, NULL if not found                             *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   11/07/1995 BRR : Created.                                             *
 *=========================================================================*/
char * MessageListClass::Get_Message(int id)
{
	TextLabelClass * gadg;

	//------------------------------------------------------------------------
	// Scan the message list, searching for the given ID
	//------------------------------------------------------------------------
	if (MessageList) {
		gadg = MessageList;
		while (gadg) {
			if ((int)gadg->UserData2 == id) {
				return(gadg->Text);
			}
			gadg = (TextLabelClass *)gadg->Get_Next();
		}
	}

	return(NULL);

}	// end of Get_Message


/***************************************************************************
 * MessageListClass::Get_Label -- retrieves given text label               *
 *                                                                         *
 * INPUT:                                                                  *
 *      id         ID of message to get                                    *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      ptr to message text, NULL if not found                             *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   11/07/1995 BRR : Created.                                             *
 *=========================================================================*/
TextLabelClass * MessageListClass::Get_Label(int id)
{
	TextLabelClass * gadg;

	//------------------------------------------------------------------------
	// Scan the message list, searching for the given ID
	//------------------------------------------------------------------------
	if (MessageList) {
		gadg = MessageList;
		while (gadg) {
			if ((int)gadg->UserData2 == id) {
				return(gadg);
			}
			gadg = (TextLabelClass *)gadg->Get_Next();
		}
	}

	return(NULL);

}	// end of Get_Label


/// <summary>
/// Replaces the text, id and remaining lifetime of the message carrying the id given, leaving
/// it where it stands in the list. The new id retires the one it was found by, so a later
/// search does not return the same message again. The text must fit a message buffer and must
/// not need wrapping; only the first label of a wrapped message is reached.
/// </summary>
/// <returns>bool; Was a message carrying that id found?</returns>
bool MessageListClass::Replace_Message(int id, int new_id, char const * txt, int timeout)
{
	if (txt == NULL) {
		return(false);
	}

	TextLabelClass * label = Get_Label(id);
	if (label == NULL) {
		return(false);
	}

	// The eviction and expiry paths free a buffer by comparing it against the label's text
	// pointer, so that pointer has to go on pointing into MessageBuffers.
	for (int i = 0; i < MAX_NUM_MESSAGES; i++) {
		if (label->Text == MessageBuffers[i]) {
			std::snprintf(MessageBuffers[i], sizeof(MessageBuffers[i]), "%s", txt);
			label->UserData1 = (timeout == -1) ? 0 : TickCount + timeout;
			label->UserData2 = new_id;
			return(true);
		}
	}

	return(false);
}


/***************************************************************************
 * MessageListClass::Concat_Message -- concats the given message           *
 *                                                                         *
 * INPUT:                                                                  *
 *      name         name of sender; NULL = none                           *
 *      id            ID of message to concatenate to                      *
 *      txt         text to concatenate onto existing message              *
 *      timeout      new timeout for message                               *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      1 = OK, 0 = error (id or name not found)                           *
 *                                                                         *
 * WARNINGS:                                                               *
 *      If the required message doesn't exist, this routine does nothing.  *
 *                                                                         *
 * HISTORY:                                                                *
 *   11/07/1995 BRR : Created.                                             *
 *=========================================================================*/
int MessageListClass::Concat_Message(char const * name, int id, char const * txt, int timeout)
{
	int min_chars;
	int max_chars;
	char * msg;
	TextLabelClass * tlabel = NULL;
	int found;

	//------------------------------------------------------------------------
	// If no name is given, or the concatenation feature is turned off,
	// don't concatenate the message
	//------------------------------------------------------------------------
	if (name == NULL || txt == NULL || !EnableOverflow) {
		return(0);
	}

	//------------------------------------------------------------------------
	// Scan through all active messages, searching for one with a matching
	// name & ID
	//------------------------------------------------------------------------
	found = 0;
	if (MessageList) {
		tlabel = MessageList;
		while (tlabel) {
			if ((int)tlabel->UserData2 == id &&
				!memcmp(tlabel->Text,name,strlen(name))) {
				found = 1;
				break;
			}
			tlabel = (TextLabelClass *)tlabel->Get_Next();
		}
	}

	//------------------------------------------------------------------------
	// name and ID not found; return
	//------------------------------------------------------------------------
	if (!found) {
		return(0);
	}

	//------------------------------------------------------------------------
	// set a pointer to the text string, plus the name and colon
	//------------------------------------------------------------------------
	msg = tlabel->Text + strlen(name) + 1;

	//------------------------------------------------------------------------
	// If there's room enough in the message, just add the given string
	//------------------------------------------------------------------------
	if ((strlen(msg) + strlen(txt)) < (unsigned)MaxChars) {

		//---------------------------------------------------------------------
		// We need to trim the message if there is no room to draw it
		//---------------------------------------------------------------------
		char *concat_test = new char [MaxChars+1];
		FontClass *font = Font_From_TPF(tlabel->Style);
//		Fancy_Text_Print(TXT_NONE, 0, 0, tlabel->Color, TBLACK, tlabel->Style);
		int name_width = Shown_Width(font, tlabel->Text) - Shown_Width(font, msg);
		int width;

		strcpy (concat_test, msg);
		strcat (concat_test, txt);
		width = Shown_Width(font, concat_test) + name_width;
		min_chars = 10;

		while (width >= Line_Width()){

			max_chars = strlen (msg);
			if (max_chars < min_chars) {
				max_chars = min_chars;
			}

			Trim_Message (NULL, msg, min_chars, max_chars, 0);

			strcpy (concat_test, msg);
			strcat (concat_test, txt);

			width = Shown_Width(font, concat_test) + name_width;
		};

		delete [] concat_test;

		strcat (msg,txt);
	}

	//------------------------------------------------------------------------
	// Otherwise, trim off some characters from the beginning of the
	// message.  Trim off at least enough to leave room for the new text.
	// Trim from left to right to remove the minimum required text.
	//------------------------------------------------------------------------
	else {
		min_chars = (strlen(msg) + strlen(txt)) - MaxChars;
		max_chars = strlen(msg);
		if (max_chars < min_chars) {
			max_chars = min_chars;
		}
		Trim_Message (NULL, msg, min_chars, max_chars, 0);
		strcat (msg, txt);
	}

	//------------------------------------------------------------------------
	// Set the new timeout value for the message
	//------------------------------------------------------------------------
	if (timeout==-1) {
		tlabel->UserData1 = 0;
	}
	else {
		tlabel->UserData1 = TickCount + timeout;
	}

	return(1);

}	// end of Concat_Message



/***********************************************************************************************
 * MessageListClass::Set_Edit_Focus -- Give the gadget system focus to the edit box            *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    Nothing                                                                           *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *    10/19/96 4:41PM ST : Created                                                             *
 *=============================================================================================*/
void MessageListClass::Set_Edit_Focus (void)
{
	if (IsEdit) EditLabel->Set_Focus();
}


/***********************************************************************************************
 * MessageListClass::Has_Edit_Focus -- Find out if the edit box has the input focus            *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    Nothing                                                                           *
 *                                                                                             *
 * OUTPUT:   Nothing                                                                           *
 *                                                                                             *
 * WARNINGS: None                                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *    10/19/96 4:41PM ST : Created                                                             *
 *=============================================================================================*/
bool MessageListClass::Has_Edit_Focus (void)
{
	if (IsEdit){
		return(EditLabel->Has_Focus());
	}else{
		return(false);
	}
}



/***************************************************************************
 * MessageListClass::Add_Edit -- Adds editable string to message list      *
 *                                                                         *
 * INPUT:                                                                  *
 *    color         color of edit message                                  *
 *    style         style of edit message                                  *
 *    to            string: who to send to; NULL = none                    *
 *      cursor      character to use as a cursor; 0 = none                 *
 *                                                                         *
 * OUTPUT:                                                                 *
 *    ptr to new TextLabelClass                                            *
 *                                                                         *
 * WARNINGS:                                                               *
 *    none.                                                                *
 *                                                                         *
 * HISTORY:                                                                *
 *   05/22/1995 BRR : Created.                                             *
 *=========================================================================*/
TextLabelClass * MessageListClass::Add_Edit(int color,
	TextPrintType style, char * to, char cursor, int width)
{
	int i;
	TextLabelClass * txtlabel;

	//------------------------------------------------------------------------
	// Do nothing if we're already in "edit" mode
	//------------------------------------------------------------------------
	if (IsEdit) {
		EditLabel->Set_Focus();
		return(NULL);
	}

	//------------------------------------------------------------------------
	// Remove the top-most message if we're about to exceed the max allowed
	//------------------------------------------------------------------------
	if (AdjustEdit && ((Num_Messages() + 1) > MaxMessages)) {
		txtlabel = MessageList;
		MessageList = (TextLabelClass *)txtlabel->Remove();
		for (i = 0; i < MAX_NUM_MESSAGES; i++) {
			if (txtlabel->Text == MessageBuffers[i])
				BufferAvail[i] = 1;
		}
		delete txtlabel;
	}

	//------------------------------------------------------------------------
	// If no 'to' field was passed in, ignore it
	//------------------------------------------------------------------------
	if (!to) {
		to = (char *)"";
	}

	//------------------------------------------------------------------------
	// Set the cursor character
	//------------------------------------------------------------------------
	CursorChar = cursor;

	//------------------------------------------------------------------------
	//	Initialize the buffer positions; create a new text label object
	//------------------------------------------------------------------------
	memset (EditBuf, 0, sizeof(EditBuf));
	UTF8::Copy(EditBuf, sizeof(EditBuf), to);
	OverflowBuf[0] = 0;
	EditCurPos = EditInitPos = strlen(EditBuf);
	EditLabel = new TextLabelClass (EditBuf, EditX, EditY,
		color, style);

	if (width > 0) {
		Width = width;
	}

	if (EditLabel) {
		IsEdit = 1;
		EditLabel->Set_Focus();
	}
	else {
		IsEdit = 0;
	}

	//------------------------------------------------------------------------
	// If the edit field appears over the message list, recompute the y-value
	// for all messages.  Also, adjust MaxMessages down by one, since there
	// is now one less slot available.
	//------------------------------------------------------------------------
	if (AdjustEdit) {
		Compute_Y();
		MaxMessages--;
	}

	return(EditLabel);

}	// end of Add_Edit


/***************************************************************************
 * MessageListClass::Remove_Edit -- removes the edit field                 *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      none.                                                              *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   11/06/1995 BRR : Created.                                             *
 *=========================================================================*/
void MessageListClass::Remove_Edit(void)
{
	//------------------------------------------------------------------------
	// If the edit field is active, delete it
	//------------------------------------------------------------------------
	if (IsEdit) {
		IsEdit = 0;
		delete EditLabel;

		//.....................................................................
		// If the edit field appears over the message list, recompute the
		// y-value for all messages.  Adjust MaxMessages back up, since there
		// is now a new available slot.
		//.....................................................................
		if (AdjustEdit) {
			Compute_Y();
			MaxMessages++;
		}
	}

}	// end if Remove_Edit


/***************************************************************************
 * MessageListClass::Get_Edit_Buf -- gets edit buffer                      *
 *                                                                         *
 * INPUT:                                                                  *
 *    none.                                                                *
 *                                                                         *
 * OUTPUT:                                                                 *
 *    ptr to edit buffer, minus the "To:" header                           *
 *                                                                         *
 * WARNINGS:                                                               *
 *    none.                                                                *
 *                                                                         *
 * HISTORY:                                                                *
 *   05/21/1995 BRR : Created.                                             *
 *=========================================================================*/
char * MessageListClass::Get_Edit_Buf(void)
{
	return(EditBuf + EditInitPos);

}	// end of Get_Edit_Buf


/***************************************************************************
 * MessageListClass::Set_Edit_Color -- sets color of edit gizmo            *
 *                                                                         *
 * INPUT:                                                                  *
 *      color      color to set edit label to                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      none.                                                              *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   12/08/1995 BRR : Created.                                             *
 *=========================================================================*/
void MessageListClass::Set_Edit_Color(int color)
{
	if (IsEdit) {
		EditLabel->Color = color;
	}

}	// end of Set_Edit_Color


/***************************************************************************
 * MessageListClass::Manage -- Manages multiplayer messages                *
 *                                                                         *
 * If this routine returns TRUE, the caller should update the display.     *
 *                                                                         *
 * INPUT:                                                                  *
 *    none.                                                                *
 *                                                                         *
 * OUTPUT:                                                                 *
 *    none.                                                                *
 *                                                                         *
 * WARNINGS:                                                               *
 *    0 = no change has occurred, 1 = changed                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   05/05/1995 BRR : Created.                                             *
 *=========================================================================*/
int MessageListClass::Manage (void)
{
	TextLabelClass * txtlabel;
	TextLabelClass * next;
	int changed = 0;
	int i;

	//------------------------------------------------------------------------
	// Loop through all messages
	//------------------------------------------------------------------------
	txtlabel = MessageList;
	while (txtlabel) {

		//.....................................................................
		// If this message's time is up, remove it from the list
		//.....................................................................
		if (txtlabel->UserData1 != 0 && TickCount > (int)txtlabel->UserData1) {

			//..................................................................
			//	Save the next ptr in the list; remove this entry
			//..................................................................
			next = (TextLabelClass *)txtlabel->Get_Next();
			MessageList = (TextLabelClass *)txtlabel->Remove();
			for (i = 0; i < MAX_NUM_MESSAGES; i++) {
				if (txtlabel->Text == MessageBuffers[i]) {
					BufferAvail[i] = 1;
				}
			}
			delete txtlabel;
			changed = 1;
			txtlabel = next;
		}
		else {
			txtlabel = (TextLabelClass *)txtlabel->Get_Next();
		}
	}

	//------------------------------------------------------------------------
	// If a changed has been made, recompute the y-coord of all messages
	//------------------------------------------------------------------------
	if (changed) {
		Compute_Y();
	}

	return(changed);

}	// end of Manage


/***************************************************************************
 * MessageListClass::Input -- Handles input for sending messages           *
 *                                                                         *
 * INPUT:                                                                  *
 *    input         key value to process                                   *
 *                                                                         *
 * OUTPUT:                                                                 *
 *    1 = caller should redraw the message list (no need to complete       *
 *        refresh, though)                                                 *
 *    2 = caller should completely refresh the display.                    *
 *    3 = caller should send the edit message.                             *
 *        (sets 'input' to 0 if it processes it.)                          *
 *      4 = caller should send the Overflow buffer                         *
 *                                                                         *
 * WARNINGS:                                                               *
 *    none.                                                                *
 *                                                                         *
 * HISTORY:                                                                *
 *   05/05/1995 BRR : Created.                                             *
 *=========================================================================*/
int MessageListClass::Input(KeyNumType &input)
{
	KeyASCIIType ascii;
	int retcode = 0;
	int numchars;

	//------------------------------------------------------------------------
	// Do nothing if nothing to do.
	//------------------------------------------------------------------------
	if (input == KN_NONE) {
		return(0);
	}

	//------------------------------------------------------------------------
	// Leave mouse events alone.
	//------------------------------------------------------------------------
	if ( (input & (~KN_RLSE_BIT))==KN_LMOUSE ||
		(input & (~KN_RLSE_BIT))==KN_RMOUSE) {
		return(0);
	}

	//------------------------------------------------------------------------
	// If we're in 'edit mode', handle keys
	//------------------------------------------------------------------------
	if (IsEdit) {


		ascii = (KeyASCIIType)Keyboard->To_ASCII(input);

		/*
		**	Allow numeric keypad presses to map to ascii numbers
		*/
		if ((input & WWKEY_VK_BIT) && ascii >='0' && ascii <= '9') {

			input = (KeyNumType)(input & ~WWKEY_VK_BIT);

		} else {
			/*
			**	Filter out all special keys except return, escape and backspace
			*/
			if ((!(input & WWKEY_VK_BIT) && !(input & KN_BUTTON)
					&& UTF8::Is_Printable((char32_t)ascii))
				|| (input & 0xff)== (KN_RETURN & 0xff)
				|| (input & 0xff)== (KN_BACKSPACE & 0xff)
				|| (input & 0xff)== (KN_ESC & 0xff) ) {

				//ascii = (KeyASCIIType)(Keyboard->To_ASCII(input));
			} else {
				input = KN_NONE;
				return(0);
			}
		}



		switch (ascii) {
			//..................................................................
			//	ESC = abort message
			//..................................................................
			case KA_ESC & 0xff:
				Remove_Edit();
				retcode = 2;
				input = KN_NONE;
				break;

			//..................................................................
			//	RETURN = send the message.
			// Add a space to the end, in case another message gets concatenated
			// onto this one after we send it; then, they won't be mushed
			// together.
			//..................................................................
			case KA_RETURN & 0xff:
				if (EditCurPos == EditInitPos) {
					retcode = 0;
					input = KN_NONE;
					break;
				}
				if ( (EditCurPos - EditInitPos) < (MaxChars - 1) ) {
					EditBuf[EditCurPos] = ' ';
					EditCurPos++;
					EditBuf[EditCurPos] = 0;
				}
				Remove_Edit();
				retcode = 3;
				input = KN_NONE;
				break;

			//..................................................................
			//	BACKSPACE = remove a character
			//..................................................................
			case KA_BACKSPACE & 0xff:
				if (EditCurPos > EditInitPos) {
					EditCurPos = (int)(UTF8::Previous(EditBuf + EditInitPos, EditBuf + EditCurPos) - EditBuf);
					EditBuf[EditCurPos] = 0;
					retcode = 2;
				}
				input = KN_NONE;
				EditLabel->Set_Focus();
				break;

			//..................................................................
			// default: add a character.  Reserve the last buffer position for
			// null.  (EditCurPos - EditInitPos) is the buffer index # of the
			// next character, after the "To:" prefix.
			//..................................................................
			default:
				EditLabel->Set_Focus();
				bool overflowed = false;
				if (UTF8::Is_Printable((char32_t)ascii)) {
					char encoded[UTF8::MAX_SEQUENCE];
					int length = UTF8::Encode((char32_t)ascii, encoded);
					if ( (EditCurPos - EditInitPos) + length < MaxChars ) {

						memcpy(EditBuf + EditCurPos, encoded, length);
						EditCurPos += length;
						EditBuf[EditCurPos] = 0;
						retcode = 1;

						/*
						**	Verify that the additional character would not overrun the on screen edit box.
						*/
						//Fancy_Text_Print(TXT_NONE, 0, 0, EditLabel->Color, TBLACK, EditLabel->Style);
						FontClass *font = Font_From_TPF(EditLabel->Style);
						int width = Shown_Width(font, EditBuf);
						if (width >= Line_Width()-10) {
							overflowed = true;
							EditCurPos -= length;
							EditBuf[EditCurPos] = 0;
							retcode = 0;
						}
					} else {
					//............................................................
					// If there's no room in the buffer, and overflow is enabled,
					// trim the extra characters off (from right to left, to
					// remove the max possible characters), and then add the new
					// character in.
					//............................................................
						overflowed = true;
					}

					if (/*BGEnableOverflow &&*/ overflowed) {
						numchars = Trim_Message (OverflowBuf, EditBuf + EditInitPos,
							OverflowStart,OverflowEnd, 1);
						EditCurPos -= numchars;
						memcpy(EditBuf + EditCurPos, encoded, length);
						EditCurPos += length;
						EditBuf[EditCurPos] = 0;
						retcode = 4;
					}
				}
				input = KN_NONE;
				break;
		}
	}

	return(retcode);

}	// end of Input


int MessageListClass::Text_Left(void)
{
	return(Super_Bar_Text_Left(MessageX));
}


// The size the message document draws the list at, in percent of the game's own font: the Message Size setting, and the
// element's own Scale while HudFramework is on.
static int Shown_Percent(void)
{
	return(std::max(1, Hud_Drawn_Settings(HUD_MESSAGES).Scale));
}


/// <summary>
/// The width a line may take, in pixels of the game's font before the list's size enlarges it: the list width less the
/// shift that moves the text right of the superweapon column, and cut at the build panel's left edge while the panel
/// floats over the view. A line is never narrower than MIN_LINE_WIDTH, so a narrow screen still wraps its text.
/// </summary>
int MessageListClass::Line_Width(void)
{
	int const shift = Text_Left() - MessageX;
	int const stock = std::max(Width - shift, Width / 2);
	int const beside_panel = Hud_Text_Right(Text_Left() + stock) - Text_Left();
	return(std::max(std::min(stock, beside_panel) * 100 / Shown_Percent(), MIN_LINE_WIDTH));
}


int MessageListClass::Text_Right(void)
{
	int right = Text_Left();
	GadgetClass * gadg = MessageList;
	while (gadg) {
		TextLabelClass const * label = (TextLabelClass const *)gadg;
		right = std::max(right, label->X + Shown_Width(Font_From_TPF(label->Style), label->Text) * Shown_Percent() / 100);
		gadg = (GadgetClass *)gadg->Get_Next();
	}
	return(right);
}


int MessageListClass::Text_Limit(void)
{
	return(Text_Left() + Line_Width() * Shown_Percent() / 100);
}


// The point where text breaks to fit the width: its last space that fits, else the first character that does not.
// Returns the text when not even its first character fits.
static char * Break_Point(FontClass * font, char * text, int width)
{
	double used = 0;
	char * space = NULL;
	char * at = text;
	while (*at) {
		int length = 0;
		used += Shown_Char_Width(font, UTF8::Peek(at, length));
		if (used > width) {
			break;
		}
		if (*at == ' ' && at != text) {
			space = at;
		}
		at += length;
	}
	return(space != NULL ? space : at);
}


int MessageListClass::Free_Buffer(void)
{
	for (int i = 0; i < MAX_NUM_MESSAGES; i++) {
		if (BufferAvail[i]) {
			return(i);
		}
	}
	return(-1);
}


/// <summary>
/// Splits each message line wider than the width at its last space that fits, and moves the rest of the line into a
/// new line below it. When no message buffer is free, the lines left wide keep their text and Place_Labels clips them.
/// </summary>
void MessageListClass::Rewrap_Labels(int width)
{
	std::vector<TextLabelClass *> lines;
	for (GadgetClass * gadg = MessageList; gadg; gadg = (GadgetClass *)gadg->Get_Next()) {
		lines.push_back((TextLabelClass *)gadg);
	}

	bool changed = false;
	for (size_t i = 0; i < lines.size(); i++) {
		TextLabelClass * label = lines[i];
		FontClass * font = Font_From_TPF(label->Style);
		if (Shown_Width(font, label->Text) <= width) {
			continue;
		}
		char * const cut = Break_Point(font, label->Text, width);
		if (cut == label->Text) {
			continue;
		}
		int const slot = Free_Buffer();
		if (slot < 0) {
			break;
		}
		char * const rest = *cut == ' ' ? cut + 1 : cut;
		if (*rest == '\0') {
			continue;
		}
		snprintf(MessageBuffers[slot], sizeof(MessageBuffers[slot]), "%s", rest);
		*cut = '\0';

		TextLabelClass * tail = new TextLabelClass(MessageBuffers[slot], label->X, label->Y, label->Color, label->Style);
		tail->UserData1 = label->UserData1;
		tail->UserData2 = label->UserData2;
		BufferAvail[slot] = 0;
		lines.insert(lines.begin() + i + 1, tail);
		changed = true;
	}
	if (!changed) {
		return;
	}

	for (TextLabelClass * label : lines) {
		label->Zap();
	}
	while (MaxMessages > 0 && (int)lines.size() > MaxMessages) {
		TextLabelClass * oldest = lines.front();
		lines.erase(lines.begin());
		for (int i = 0; i < MAX_NUM_MESSAGES; i++) {
			if (oldest->Text == MessageBuffers[i]) {
				BufferAvail[i] = 1;
			}
		}
		delete oldest;
	}

	MessageList = NULL;
	for (TextLabelClass * label : lines) {
		if (MessageList) {
			label->Add_Tail(*MessageList);
		} else {
			MessageList = label;
		}
	}
	Compute_Y();
}


/// <summary>
/// Moves the message labels and an edit line attached to the list to the text edge, top row and line width of this frame.
/// While the superweapon column moves the text edge, the lines are re-wrapped to the line width first.
/// </summary>
void MessageListClass::Place_Labels(void)
{
	int const left = Text_Left();
	int const width = Line_Width();
	if (left != MessageX || width != Width) {
		Rewrap_Labels(width);
	}
	if (MessageList) {
		GadgetClass * gadg = MessageList;
		while (gadg) {
			((TextLabelClass *)gadg)->X = left;
			((TextLabelClass *)gadg)->PixWidth = width;
			gadg = (GadgetClass *)gadg->Get_Next();
		}
	}
	if (IsEdit && AdjustEdit) {
		EditLabel->X = left;
		EditLabel->Y = Hud_Text_Top(MessageY);
		EditLabel->PixWidth = width;
	}
	Compute_Y();
}


// Prints a line once more without its background. A line is lower than its letters are high, so the background of the line below
// it has covered the tails of its letters.
static void Print_Letters_Again(TextLabelClass const & label)
{
	Conquer_Clip_Text_Print(label.Text, *LogicalSurface, LogicalSurface->Get_Rect(), Point2D(label.X, label.Y), ColorSchemes[label.Color], TBLACK, label.Style, label.PixWidth);
}


/***************************************************************************
 * MessageListClass::Draw -- draws messages                                *
 *                                                                         *
 * INPUT:                                                                  *
 *    none                                                                 *
 *                                                                         *
 * OUTPUT:                                                                 *
 *    none.                                                                *
 *                                                                         *
 * WARNINGS:                                                               *
 *    none.                                                                *
 *                                                                         *
 * HISTORY:                                                                *
 *   05/22/1995 BRR : Created.                                             *
 *=========================================================================*/
void MessageListClass::Draw(void)
{
	char txt[2] = {0,0};

	Place_Labels();
	if (IsEdit) {
		Hide_Mouse();
		EditLabel->Draw_Me(true);
		FontClass *font = Font_From_TPF(this->EditLabel->Style);
		if (CursorChar && (EditCurPos - EditInitPos) < (MaxChars - 1) && EditLabel->Has_Focus()) {
			txt[0] = CursorChar;
			Fancy_Text_Print(txt,
				*LogicalSurface,
				LogicalSurface->Get_Rect(),
				Point2D(EditLabel->X + font->String_Pixel_Width(EditLabel->Text),
				EditLabel->Y),
				ColorSchemes[EditLabel->Color],
				TBLACK,
				EditLabel->Style);
		}

		Show_Mouse();
	}
	if (MessageList) {
		MessageList->Draw_All();
		if (IsEdit && AdjustEdit) {
			Print_Letters_Again(*EditLabel);
		}
		for (GadgetClass const * gadg = MessageList; gadg->Get_Next() != NULL; gadg = (GadgetClass const *)gadg->Get_Next()) {
			Print_Letters_Again(*(TextLabelClass const *)gadg);
		}
	}

}	// end of Draw


std::string MessageListClass::Picture_Key(void)
{
	if (IsEdit || MessageList == NULL) {
		return(std::string());
	}
	Place_Labels();
	std::string key;
	auto const add = [&](int value) {key.append((char const *)&value, sizeof(value));};
	add(Options.TextBackgroundColor);
	for (GadgetClass const * gadg = MessageList; gadg != NULL; gadg = (GadgetClass const *)gadg->Get_Next()) {
		TextLabelClass const & label = *(TextLabelClass const *)gadg;
		if ((label.Style & (TPF_CENTER|TPF_RIGHT)) != 0 || strpbrk(label.Text, "\t\r\n") != NULL) {
			return(std::string());
		}
		ColorScheme const * const scheme = Text_Scheme(ColorSchemes[label.Color]);
		std::optional<RGBClass> const color = UIControls.DialogColors.Print_Color_For(UI_CONTROL_LABEL, label.Is_Disabled());
		add(label.X);
		add(label.Y);
		add(label.PixWidth);
		add(label.Style);
		add(scheme->Converter->Convert_Pixel(scheme->Color));
		add(scheme->Converter->Convert_Pixel(scheme->Bright));
		add(color ? color->Get_Red() << 16 | color->Get_Green() << 8 | color->Get_Blue() : -1);
		// The text's end mark parts it from the next label.
		key.append(label.Text, strlen(label.Text) + 1);
	}
	return(key);
}


Rect MessageListClass::Picture_Area(void) const
{
	int const margin = 2;
	Rect area;
	for (GadgetClass const * gadg = MessageList; gadg != NULL; gadg = (GadgetClass const *)gadg->Get_Next()) {
		TextLabelClass const & label = *(TextLabelClass const *)gadg;
		FontClass const * const font = Font_From_TPF(label.Style);
		int const width = std::min(font->String_Pixel_Width(label.Text), label.PixWidth);
		area = Union(area, Rect(label.X, label.Y, width + margin, font->Get_Height() + margin));
	}
	return(area);
}


/***************************************************************************
 * MessageListClass::Num_Messages -- returns # messages in the list        *
 *                                                                         *
 * INPUT:                                                                  *
 *    none.                                                                *
 *                                                                         *
 * OUTPUT:                                                                 *
 *    # of messages, including the edit field if it's above the messages   *
 *                                                                         *
 * WARNINGS:                                                               *
 *    none.                                                                *
 *                                                                         *
 * HISTORY:                                                                *
 *   06/26/1995 BRR : Created.                                             *
 *=========================================================================*/
int MessageListClass::Num_Messages(void)
{
	GadgetClass * gadg;
	int num;

	num = 0;

	if (MessageList) {
		gadg = MessageList;
		while (gadg) {
			num++;
			gadg = (GadgetClass *)gadg->Get_Next();
		}
	}

	if (IsEdit && AdjustEdit) {
		num++;
	}

	return(num);

}	// end of Num_Messages


std::vector<MessageLineType> MessageListClass::Display_Lines(void)
{
	// The message document does not draw through Draw, so the lines are wrapped for this frame here.
	Place_Labels();

	std::vector<MessageLineType> lines;
	if (IsEdit) {
		std::string text = EditLabel->Text;
		if (CursorChar && (EditCurPos - EditInitPos) < (MaxChars - 1) && EditLabel->Has_Focus()) {
			text += CursorChar;
		}
		lines.push_back({text, EditLabel->Color, true});
	}
	for (GadgetClass * gadget = MessageList; gadget != NULL; gadget = (GadgetClass *)gadget->Get_Next()) {
		TextLabelClass const * label = (TextLabelClass *)gadget;
		lines.push_back({label->Text, label->Color, false});
	}
	return(lines);
}


/// <summary>
/// The screen row just below the last message line, or 0 while the list shows no line.
/// </summary>
int MessageListClass::Bottom_Y(void)
{
	int const lines = Num_Messages();
	return(lines > 0 ? Hud_Text_Top(MessageY) + lines * Height * Shown_Percent() / 100 : 0);
}


/***************************************************************************
 * MessageListClass::Set_Width -- sets allowable width of messages         *
 *                                                                         *
 * INPUT:                                                                  *
 *    width      pixel width                                               *
 *                                                                         *
 * OUTPUT:                                                                 *
 *    none.                                                                *
 *                                                                         *
 * WARNINGS:                                                               *
 *    none.                                                                *
 *                                                                         *
 * HISTORY:                                                                *
 *   06/26/1995 BRR : Created.                                             *
 *=========================================================================*/
void MessageListClass::Set_Width(int width)
{
	GadgetClass * gadg;

	width = width - 8;
	Width = width;
	DebugString("MessageListClass::Set_Width(%d)\n", width);

	if (MessageList) {
		gadg = MessageList;
		while (gadg) {
			((TextLabelClass *)gadg)->PixWidth = width;
			gadg = (GadgetClass *)gadg->Get_Next();
		}
	}

	if (IsEdit) {
		EditLabel->PixWidth = width;
	}

}	// end of Set_Width


/***************************************************************************
 * MessageListClass::Trim_Message -- trims chars off start of message      *
 *                                                                         *
 * INPUT:                                                                  *
 *      dest            buffer to store removed characters in; NULL = none *
 *      src            text buffer to trim                                 *
 *      min_chars      min # chars that must be trimmed off                *
 *      max_chars      max # chars allowed to trim                         *
 *      scandir         0 = left-to-right, 1 = right-to-left               *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      # characters removed                                               *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   11/07/1995 BRR : Created.                                             *
 *=========================================================================*/
int MessageListClass::Trim_Message(char * dest, char * src, int min_chars,
	int max_chars, int scandir)
{
	int i;
	int len;
	int found;

	//------------------------------------------------------------------------
	// validate parameters
	//------------------------------------------------------------------------
	if (min_chars <= 0) {
		return(0);
	}

	len = strlen (src);
	if (max_chars > len) {
		max_chars = len;
	}

	//------------------------------------------------------------------------
	// find 1st available white space; if there is none, just trim off
	// 'min_chars' characters.  'i' will be the number of chars to trim.
	// The chars removed will include the white space.
	//------------------------------------------------------------------------
	found = 0;
	//........................................................................
	// scan from left to right
	//........................................................................
	if (scandir == 0) {
		for (i = min_chars; i <= max_chars; i++) {
			//if (isspace(src[i - 1])) {
			if (src[i - 1] != 0 && (unsigned)src[i - 1] <= _CONTROL) {
				found = 1;
				break;
			}
		}
	}
	//........................................................................
	// scan from right to left
	//........................................................................
	else {
		for (i = max_chars; i >= min_chars; i--) {
			//if (isspace(src[i - 1])) {
			if (src[i - 1] != 0 && (unsigned)src[i - 1] <= _CONTROL) {
				found = 1;
				break;
			}
		}
	}
	//........................................................................
	// If no whitespace was found, just set 'i' to the min # characters
	//........................................................................
	if (!found) {
		i = min_chars;
	}

	i = (int)UTF8::Boundary_Before(src, i);

	//------------------------------------------------------------------------
	// Save trimmed characters in the dest buffer, if there is one
	//------------------------------------------------------------------------
	if (dest) {
		memcpy (dest, src, i * sizeof(dest[0]));
		dest[i] ='\0';
	}

	//------------------------------------------------------------------------
	// Shift characters over in the source buffer
	//------------------------------------------------------------------------
	memmove (src, src + i, (len - i + 1) * sizeof(src[0]));

	return(i);

}	// end of Trim_Message


/***************************************************************************
 * MessageListClass::Compute_Y -- recomputes y-coord for all messages      *
 *                                                                         *
 * INPUT:                                                                  *
 *      none.                                                              *
 *                                                                         *
 * OUTPUT:                                                                 *
 *      none.                                                              *
 *                                                                         *
 * WARNINGS:                                                               *
 *      none.                                                              *
 *                                                                         *
 * HISTORY:                                                                *
 *   11/07/1995 BRR : Created.                                             *
 *=========================================================================*/
void MessageListClass::Compute_Y(void)
{
	GadgetClass * gadg;
	int y;

	//------------------------------------------------------------------------
	// If the editable message is attached to the message list, 'AdjustEdit'
	// will be set; so, adjust all y-values downward one line.  Otherwise,
	// the editable message has its own screen coordinates.
	//------------------------------------------------------------------------
	if (IsEdit && AdjustEdit) {
		y = Hud_Text_Top(MessageY) + Height;
	}
	else {
		y = Hud_Text_Top(MessageY);
	}
	if (MessageList) {
		gadg = MessageList;
		while (gadg) {
			gadg->Y = y;
			gadg = (GadgetClass *)gadg->Get_Next();
			y += Height;
		}
	}

}	// end of Compute_Y


/*************************** end of msglist.cpp ****************************/
