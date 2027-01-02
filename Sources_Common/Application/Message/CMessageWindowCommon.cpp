/*
    Copyright (c) 2007 Cyrus Daboo. All rights reserved.
    
    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at
    
        http://www.apache.org/licenses/LICENSE-2.0
    
    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/


// Source for CMessageWindow class

#include "CMessageWindow.h"

#include "CActionManager.h"
#include "CAddressList.h"
#include "CAttachmentList.h"
#include "CBinHexFilter.h"
#include "CBodyTable.h"
#include "CCharsetManager.h"
#include "CErrorHandler.h"
#include "CFormattedTextDisplay.h"
#include "CMailAccountManager.h"
#include "CMailboxPopup.h"
#include "CMailboxWindow.h"
#include "CMailControl.h"
#include "CMbox.h"
#include "CMboxProtocol.h"
#include "CMessage.h"
#include "CMulberryCommon.h"
#include "CNetworkException.h"
#include "CPluginManager.h"
#include "CPreferences.h"
#include "CProgress.h"
#include "CReplyChooseDialog.h"
#include "CSecurityPlugin.h"
#ifdef __use_speech
#include "CSpeechSynthesis.h"
#endif
#include "CSpellPlugin.h"
#if __dest_os == __mac_os || __dest_os == __mac_os_x
#include "CStringResources.h"
#endif
#include "CTaskClasses.h"
#include "CUUFilter.h"

#if __framework == __powerplant
#include "CBalloonDialog.h"
#include "CVisualProgress.h"
#include "CWaitCursor.h"
#elif __framework == __mfc
#include <WIN_LDataStream.h>
#elif __framework == __jx
#include "CWaitCursor.h"
#include "UNX_LDataStream.h"
#include <JXDisplay.h>
#endif

#include <algorithm>
#include <strstream>

#if __framework != __powerplant
#include "StValueChanger.h"
#endif

// __________________________________________________________________________________________________
// C L A S S __ C M E S S A G E W I N D O W
// __________________________________________________________________________________________________

// Server logs on/off
void CMessageWindow::ServerState(bool logon)
{
#if 0
	if (logon)
	{
		// Last last append to to value before logoff
		sLastCopyTo = CServerWindow::sMainServer->GetServer()->GetMboxList()->FindMbox(sSavedCopyToMbox);

	}
	else
	{
		// Get name of current append to selection
		if ((sLastCopyTo != (CMbox*) -1) && sLastCopyTo)
			sSavedCopyToMbox = sLastCopyTo->GetFullName();
		else
			sSavedCopyToMbox = cdstring::null_str;
	}
#endif
}

// Convert text to utf16
void CMessageWindow::Text2UTF16(i18n::ECharsetCode charset)
{
	// Do charset conversion to utf16
	mUTF16Text.reset();
	std::ostrstream sout;
	if ((mShowText != NULL) && (charset != i18n::eUTF16) && i18n::CCharsetManager::sCharsetManager.ToUTF16(charset, mShowText, ::strlen(mShowText), sout))
	{
		sout << std::ends << std::ends;
		mUTF16Text.reset((unichar_t*)sout.str());
	}
}

// Reset message text
void CMessageWindow::ShowPart(CAttachment* attach)
{
	// Only do if message exists
	if (!mItsMsg)
		return;

	try
	{
		if (!attach)
			attach = mItsMsg->FirstDisplayPart();

		// Nothing can be read while the mailbox waits to reconnect
		if (attach && attach->CanDisplay() && !attach->GetData() && IsAwaitingReconnect())
		{
			ShowPartLater(attach);
			return;
		}

		// Try again if the connection was lost but is already back
		mShowText = NULL;
		unsigned long repeat = attach ? 2 : 0;
		while(repeat--)
		{
			try
			{
				mShowText = attach->ReadPart(mItsMsg);
				repeat = 0;
			}
			catch(CNetworkException& ex)
			{
				CLOG_LOGCATCH(CNetworkException&);

				// Message may have gone whilst reconnecting
				if (!ex.reconnected() || !repeat || !mItsMsg)
				{
					CLOG_LOGRETHROW;
					throw;
				}
			}
		}

		// RFC 9788 §4.5.3: hide Legacy Display Elements
		if (mShowText && attach &&
			!attach->GetContent().GetContentParameter(cMIMEParameter[eHPLegacyDisplay]).empty())
		{
			if (attach->GetContent().GetContentSubtype() == eContentSubPlain)
			{
				// Skip to first blank line (end of Legacy Display Element)
				const char* p = mShowText;
				while (*p)
				{
					if (*p == '\r' && *(p + 1) == '\n' && *(p + 2) == '\r' && *(p + 3) == '\n')
						{ mShowText = p + 4; break; }
					if (*p == '\n' && *(p + 1) == '\n')
						{ mShowText = p + 2; break; }
					p++;
				}
			}
			else if (attach->GetContent().GetContentSubtype() == eContentSubHTML)
			{
				const char* div_end = ::strstr(mShowText, "</div>");
				if (!div_end)
					div_end = ::strstr(mShowText, "</DIV>");
				if (div_end)
				{
					div_end += 6;
					while (*div_end == '\r' || *div_end == '\n')
						div_end++;
					mShowText = div_end;
				}
			}
		}

		// Do charset conversion to utf8
		Text2UTF16(attach ? attach->GetTextCharset() : i18n::eUSASCII);

		// Only do if message still exists
		if (!mItsMsg)
			return;

		mCurrentPart = attach;
		
		// Show it only if mode is not raw
		// If it is raw, someone else will take care of showing the raw text
		if (mParsing != eViewAsRaw)
			ResetText();
	}
	catch(CNetworkException& ex)
	{
		CLOG_LOGCATCH(CNetworkException&);

		// Must throw out if disconnected/reconnected and window close
		if (ex.disconnected() || ex.reconnected())
		{
			ShowPartLater(attach);

			CLOG_LOGRETHROW;
			throw;
		}
	}
	catch(...)
	{
		CLOG_LOGCATCH(...);
	}
}

// Show a note in place of the text until the mailbox has reconnected
void CMessageWindow::ShowPartLater(CAttachment* attach)
{
	// Only do if message exists
	if (!mItsMsg)
		return;

	cdstring note;
	note.FromResource("UI::Message::AwaitingReconnect");
	cdustring note_utf16(note);

	mShowText = NULL;
	mUTF16Text.reset(note_utf16.grab_c_str());
	mCurrentPart = attach;
	MessageChanged();

	// Message is set again when the mailbox is back
	mItsMsgError = true;
	ResetText();
}

// Read a message that could not be read before
void CMessageWindow::ReadAgain()
{
	if (mItsMsg && mItsMsgError && !IsAwaitingReconnect())
		SetMessage(mItsMsg);
}

// Check whether the message's mailbox has lost its connection
bool CMessageWindow::IsAwaitingReconnect() const
{
	const CMbox* mbox = mItsMsg ? mItsMsg->GetMbox() : NULL;
	return mbox && mbox->GetMsgProtocol() && mbox->GetMsgProtocol()->NeedsReconnect();
}

// Extract part to disk
void CMessageWindow::ExtractPart(CAttachment* part, bool view)
{
	// Only do if message exists
	if (!mItsMsg)
		return;

	mItsMsg->ExtractPart(part, view);
}

// Find window belonging to message or its sub-messages
CMessageWindow* CMessageWindow::FindWindow(const CMessage* theMsg, bool owned_by)
{
	// Does window already exist?
	cdmutexprotect<CMessageWindowList>::lock _lock(sMsgWindows);
	for(CMessageWindowList::iterator iter = sMsgWindows->begin(); iter != sMsgWindows->end(); iter++)
	{
		// Compare with the one we want
		CMessage* test = (*iter)->GetMessage();
		if (test && owned_by)
		{
			// Iterate to find root owner
			while(test->GetOwner())
				test = test->GetOwner();
		}

		// Do test
		if (test == theMsg)

			// Return item if found
			return *iter;
	}

	return NULL;
}

// Check for window
bool CMessageWindow::WindowExists(const CMessageWindow* wnd)
{
	cdmutexprotect<CMessageWindowList>::lock _lock(sMsgWindows);
	CMessageWindowList::iterator found = std::find(sMsgWindows->begin(), sMsgWindows->end(), wnd);
	return found != sMsgWindows->end();
}


#pragma mark ____________________________Commands

// Create a new draft
void CMessageWindow::DoNewLetter(bool option_key)
{
	// Determine context if required
	bool is_context = CPreferences::sPrefs->mContextTied.GetValue() ^ option_key;
	
	if (is_context && mItsMsg)
		// New draft with identity tied to this mailbox
		CActionManager::NewDraft(mItsMsg->GetMbox());
	else
		// New draft with default identity
		CActionManager::NewDraft();
}

// Spell check text - use hilite only mode
void CMessageWindow::OnEditSpellCheck()
{
	CSpellPlugin* speller = CPluginManager::sPluginManager.GetSpelling();
	if (speller)
	{
#if __dest_os == __win32_os
		mText->GetRichEditCtrl().SetReadOnly(false);
#endif
		speller->SpellCheck(NULL, mText, true, true);
#if __dest_os == __win32_os
		mText->GetRichEditCtrl().SetReadOnly(true);
#endif
	}
}

// Speak message
#ifdef __use_speech
void CMessageWindow::SpeakMessage()
{
	// Only do if message exists
	if (!mItsMsg)
		return;

	// Add spoken message to queue
	CSpeechSynthesis::SpeakMessage(mItsMsg, const_cast<CAttachment*>(GetCurrentPart()), false);
}
#endif

// Read previous message
void CMessageWindow::OnMessageReadPrev()
{
	// Only do if message exists
	if (!mItsMsg)
		return;

	// Check for top level message
	if (!mItsMsg->IsSubMessage())
	{
		// Get previous message to this
		CMessage* prev = mItsMsg->GetMbox()->GetPrevMessage(mItsMsg, true, true);	// <- remember to get it cached!
		bool done = false;

		while(!done)
		{
			// Loop over deleted messages
			while (prev && prev->IsDeleted() && !CPreferences::sPrefs->mOpenDeleted.GetValue())
			{
				prev = prev->GetMbox()->GetPrevMessage(prev, true, true);		// <- remember to get it cached!

				// Only do if message still exists
				if (!mItsMsg)
					return;
			}

			if (prev)
			{
				if (RedisplayMessage(prev))
					done = true;
				else
					prev = prev->GetMbox()->GetPrevMessage(prev, true, true);	// <- remember to get it cached!
			}
			else
				done = true;

			// Only do if message still exists
			if (!mItsMsg)
				return;
		}
	}
	else
	{
		// Get previous digest message to this
		CMessage* prev = mItsMsg->GetPrevDigest();
		if (prev)
		{
			RedisplayMessage(prev);
			prev->GetBody()->GetParent()->SetSeen(true);
		}
	}
}

// Read next message
void CMessageWindow::OnMessageReadNext()
{
	ReadNextMessage(false, false, false);
}

// Read next message
void CMessageWindow::ReadNextMessage(bool delete_it, bool copy_it, bool option_key)
{
	// Only do if message exists
	if (!mItsMsg)
		return;

	// Check for top level message
	if (!mItsMsg->IsSubMessage())
	{
		// Need to cache mailbox for current message as we might need it later after the message
		// has been deleted and removed from the view
		CMbox* current_mbox = mItsMsg->GetMbox();

		// Get next message to this
		CMessage* next = mItsMsg->GetMbox()->GetNextMessage(mItsMsg, true, true);	// <- remember to get it cached!
		bool done = false;

		while(!done)
		{
			// Loop over deleted messages
			while (next && next->IsDeleted() && !CPreferences::sPrefs->mOpenDeleted.GetValue())
			{
				next = next->GetMbox()->GetNextMessage(next, true, true);			// <- remember to get it cached!

				// Only do if message still exists
				if (!mItsMsg)
					return;
			}

			// Now do copy action
			if (copy_it)
			{
				// Only once, even if the next message cannot be displayed
				copy_it = false;

				// Copy the message (make sure this window is not deleted as we're using it for the next message)
				StValueChanger<bool> change(mRedisplayBlock, true);
				if (!TryCopyMessage(option_key))
					// Stop if copy not done;
					return;
			}
			
			// Now do delete action
			if (delete_it && mItsMsg)
			{
				// Delete the message (make sure this window is not deleted as we're using it for the next message)
				StValueChanger<bool> change(mRedisplayBlock, true);
				mItsMsg->ChangeFlags(NMessage::eDeleted, true);

				// Only do if message still exists
				if (!mItsMsg)
					return;
			}

			if (next)
			{
				if (RedisplayMessage(next))
					done = true;
				else
					next = next->GetMbox()->GetNextMessage(next, true, true);		// <- remember to get it cached!
			}
			else
			{
				done = true;

				// Try rolling over to next recent
				if (CPreferences::sPrefs->mDoRollover.GetValue())
					DoRollover(current_mbox);
				else
				{
					// Close if rollover not requested

					// Close window via queued task
					CCloseMessageWindowTask* task = new CCloseMessageWindowTask(this);
					task->Go();
				}
			}
		}
	}
	else
	{
		// Get next digest message to this
		CMessage* next = mItsMsg->GetNextDigest();

		// Now do copy action
		if (copy_it)
		{
			// Copy the message (make sure this window is not deleted as we're using it for the next message)
			StValueChanger<bool> change(mRedisplayBlock, true);
			if (!TryCopyMessage(option_key))
				// Stop if copy not done;
				return;
		}
			
		// Only do if message still exists
		if (!mItsMsg)
			return;

		if (next)
		{
			RedisplayMessage(next);
			next->GetBody()->GetParent()->SetSeen(true);
		}
		else
		{
			// Close window via queued task
			CCloseMessageWindowTask* task = new CCloseMessageWindowTask(this);
			task->Go();
		}
	}
}

// Delete this then read next message
void CMessageWindow::OnMessageDeleteRead()
{
	ReadNextMessage(true, false, false);
}

// Delete this then read next message
void CMessageWindow::CopyReadNextMessage(bool option_key)
{
	ReadNextMessage(false, true, option_key);
}

// Display message in existing window
bool CMessageWindow::RedisplayMessage(CMessage* theMsg)
{
	// Do not process redisplay if blocked
	if (mRedisplayBlock)
		return true;

	// Indicate close window if message deleted
	if (theMsg->IsDeleted() &&
		(!CPreferences::sPrefs->mOpenDeleted.GetValue() || CPreferences::sPrefs->mCloseDeleted.GetValue()))
	{
		return false;
	}

	// If its not cached, we cannot open it so keep the current one
	if (!theMsg->IsFullyCached())
		return true;

	// Select it in its mailbox window and force refresh
	CMailboxView* aView = theMsg->IsSubMessage() ? NULL : CMailboxView::FindView(theMsg->GetMbox());
	if (aView)
		aView->SelectMessage(theMsg);

	// Is message already displayed?
	CMessageWindow* other = FindWindow(theMsg);
	if (other)
	{
		// Select the other window and delete this
		FRAMEWORK_WINDOW_TO_TOP(other)

		// Close window via queued task
		CCloseMessageWindowTask* task = new CCloseMessageWindowTask(this);
		task->Go();
	}
	else
	{
		// Check message size first
		if (!CMailControl::CheckSizeWarning(theMsg))
			return false;

		try
		{
			// Give it to this window
			SetMessage(theMsg);
		}
		catch(CNetworkException& ex)
		{
			CLOG_LOGCATCH(CNetworkException&);

			// Must throw out if disconnected and window close
			if (ex.disconnected() || ex.reconnected())
			{
				CLOG_LOGRETHROW;
				throw;
			}
		}
		catch(...)
		{
			CLOG_LOGCATCH(...);
		}
	}

	return true;
}

// Attempt to rollover to next unseen
void CMessageWindow::DoRollover(CMbox* current_mbox)
{
	// Hide this window during rollover
#if __dest_os == __mac_os || __dest_os == __mac_os_x
	Hide();
#elif __dest_os == __win32_os
	GetParentFrame()->ShowWindow(SW_HIDE);
#elif __dest_os == __linux_os
	GetWindow()->Hide();
#endif

	// Look for possible rollover
	CMbox* next_mbox = CMailAccountManager::sMailAccountManager->GetNewMailbox(current_mbox);

	// Ask user to roll-over?
	bool done_rollover = false;
	if (next_mbox)
	{
		bool do_rollover = true;
		if (CPreferences::sPrefs->mRolloverWarn.GetValue())
		{
			bool dontshow = false;
			short answer = CErrorHandler::PutCautionAlertRsrc(true, "Alerts::Message::MessageRollover", 0, &dontshow);
			if (dontshow)
				CPreferences::sPrefs->mRolloverWarn.SetValue(false);
			if (answer == CErrorHandler::Cancel)
				do_rollover = false;
		}

		// Do rollover
		if (do_rollover)
		{
			// First block redisplay and detach original message to prevent close based on message ownership
			StValueChanger<bool> change(mRedisplayBlock, true);

			// Null out message and wipe parts list to prevent dereference of deleted message data
			mItsMsg = NULL;
			UpdatePartsList();

			// First find existing mailbox window
			CMailboxView* currentView = CMailboxView::FindView(current_mbox);

			// Look for existing new window
			CMailboxView* nextView = CMailboxView::FindView(next_mbox);

			// If new exists
			bool switched = false;
			if (nextView && currentView)
			{
				// Try to close this one
				if (currentView->TestClose())
					currentView->DoClose();

				// Pretend it worked
				currentView = nextView;

				// Indicate message selection required
				switched = true;
			}
			// Try recycle
			else if (currentView)
			{
				try
				{
					if (currentView->Recycle(next_mbox))
						// Indicate message selection required
						switched = true;
				}
				catch(...)
				{
					CLOG_LOGCATCH(...);

					// Failure while trying to open/select new mailbox

					// Just carrying on as if rollover failed
				}
			}

			// If successful switch then switch over this message window too
			if (switched)
			{
				// Get it to select the next new message
				NMessage::EFlags set_flag = NMessage::eNone;
				NMessage::EFlags unset_flag = NMessage::eNone;
				if (CPreferences::sPrefs->mUnseenNew.GetValue() && CPreferences::sPrefs->mRecentNew.GetValue())
				{
					set_flag = NMessage::eRecent;
					unset_flag = NMessage::eSeen;
				}
				else if (CPreferences::sPrefs->mUnseenNew.GetValue())
					unset_flag = NMessage::eSeen;
				else if (CPreferences::sPrefs->mRecentNew.GetValue())
					set_flag = NMessage::eRecent;
				bool ascending_seq = (next_mbox->GetShowBy() == cShowMessageAscending);
				CMessage* aMsg = next_mbox->GetNextFlagMessage(NULL, set_flag, unset_flag, true, ascending_seq, true);	// <-- get it cached

				// Message must exist
				if (aMsg)
				{
					// Select it in window
					currentView->SelectMessage(aMsg);

					// Allow display
					mRedisplayBlock = false;

					// Redisplay it in this window
					done_rollover = RedisplayMessage(aMsg);
				}
			}
		}
	}

	// Close window if no rollover
	if (!done_rollover)
	{
		// Close window via queued task
		CCloseMessageWindowTask* task = new CCloseMessageWindowTask(this);
		task->Go();
	}
	else
	{
		// Show it again
#if __dest_os == __mac_os || __dest_os == __mac_os_x
		FRAMEWORK_WINDOW_TO_TOP(this)
#elif __dest_os == __win32_os
		GetParentFrame()->ShowWindow(SW_SHOW);
#elif __dest_os == __linux_os
		GetWindow()->GetDisplay()->Synchronize();
		GetWindow()->Show();
#endif

		// Must redo this as it doesn't get triggered while window is hidden
		PostSetMessage();
	}
}

// Reply to this message
void CMessageWindow::ReplyToThisMessage(EReplyTo reply_to, bool option_key)
{
	// Only do if message exists
	if (!mItsMsg)
		return;

	// Might quote a selection
	cdstring quote;
	if (CPreferences::sPrefs->mQuoteSelection.GetValue())
		mText->GetSelectedText(quote);

	CReplyChooseDialog::ProcessChoice(mItsMsg, quote, eContentSubPlain, (mCurrentPart != NULL) && mCurrentPart->GetContent().IsTextFlowed(), reply_to,
									!(CPreferences::sPrefs->optionKeyReplyDialog.GetValue() ^ option_key));
}

// Forward this message
void CMessageWindow::ForwardThisMessage(bool option_key)
{
	// Only do if message exists
	if (!mItsMsg)
		return;

	// If there's a selection automatically quote it
	cdstring quote;
	mText->GetSelectedText(quote);

	CActionManager::ForwardMessage(mItsMsg, true, quote, eContentSubPlain, (mCurrentPart != NULL) && mCurrentPart->GetContent().IsTextFlowed(), option_key);
}

// Bounce this message
void CMessageWindow::OnMessageBounce()
{
	// Only do if message exists
	if (!mItsMsg)
		return;

	CActionManager::BounceMessage(mItsMsg);
}

// Reject this message
void CMessageWindow::OnMessageReject()
{
	// Only do if message exists
	if (!mItsMsg)
		return;

	CActionManager::RejectMessage(mItsMsg);
}

// Send this message again
void CMessageWindow::OnMessageSendAgain()
{
	// Only do if message exists
	if (!mItsMsg)
		return;

	CActionManager::SendAgainMessage(mItsMsg);
}

// Copy the message to another mailbox
bool CMessageWindow::CopyThisMessage(CMbox* mbox, bool option_key)
{
	// Only do if message exists
	if (!mItsMsg)
		return false;

	// Check for real mailbox
	if (!mbox)
	{
		CErrorHandler::PutStopAlertRsrc("Alerts::Message::MissingCopyTo");
		return false;
	}

	// Copy to another mailbox
	if (mItsMsg->GetMbox() != mbox)
	{
		bool want_delete = !mItsMsg->IsSubMessage() &&
			(CPreferences::sPrefs->deleteAfterCopy.GetValue() ^ option_key);

		// Try MOVE for non-sub-messages when delete-after is active (RFC 6851)
		bool moved = false;
		if (mItsMsg->IsSubMessage())
		{
			unsigned long ignore;
			mbox->AppendMessage(mItsMsg, ignore);
		}
		else if (want_delete)
		{
			moved = mItsMsg->GetMbox()->MoveMessage(mItsMsg->GetMessageNumber(), false, mbox);
		}

		if (!moved && !mItsMsg->IsSubMessage())
			mItsMsg->GetMbox()->CopyMessage(mItsMsg->GetMessageNumber(), false, mbox);

		// Reset any open copied to view
		CMailboxView* aView = CMailboxView::FindView(mbox);
		if (aView)
			aView->ResetTable();

		// Only do if message still exists (it does not after a move)
		if (!mItsMsg)
			return moved;

		// Delete if copy path was used
		if (!moved && want_delete &&
			!mItsMsg->IsDeleted() && mItsMsg->GetMbox()->HasAllowedFlag(NMessage::eDeleted))
			OnMessageDelete();

		return true;
	}
	else
	{
		CErrorHandler::PutStopAlertRsrc("Alerts::Message::NoCopyToSame");
		return false;
	}
}

void CMessageWindow::OnMessageFlags(NMessage::EFlags flag)
{
	// Only do if message exists
	if (!mItsMsg)
		return;

	// Toggle state
	mItsMsg->ChangeFlags(flag, !mItsMsg->HasFlag(flag));
}

// Verify/decrypt embedded message
void CMessageWindow::OnMessageViewCurrent()
{
	// Only do if message exists
	if (!mItsMsg)
		return;
		
	// Get parts table to view the currently active one
	GetPartsTable()->DoExtractCurrentPart(true);
}

// Decode embedded text as BinHex
void CMessageWindow::OnMessageDecodeBinHex()
{
	if (mShowText)
	{
		// Create data stream to hold message text
		long txt_len = ::strlen(mShowText);

		LDataStream msg_txt((char*) mShowText, txt_len);

		// Create progress dialog
#if __framework == __powerplant
		CBalloonDialog	theHandler(paneid_ProgressDialog, this);
		CProgressDialog* progress = (CProgressDialog*) theHandler.GetDialog();

		// Get the progress description
		cdstring status;
		status.FromResource("Alerts::Message::DecodeBinHex");
		progress->SetDescriptor(LStr255(status));
		theHandler.StartDialog();
#else
		CProgress progress1;
		CProgress* progress = &progress1;
#endif

		// Create full file stream
		CFullFileStream* aFile = NULL;

		try
		{
#if __framework == __powerplant
			// Just create new stream
			PPx::FSObject aSpec;
			aFile = new CFullFileStream(aSpec);
#else
			aFile = new CFullFileStream;
#endif

			// Create filter
			CBinHexFilter filter(&msg_txt, progress);
			filter.SetStream(aFile);
			filter.PutBytes(mShowText, txt_len);
		}
		catch(...)
		{
			CLOG_LOGCATCH(...);
		}
		delete aFile;
	}
}

// Decode embedded text as UU
void CMessageWindow::OnMessageDecodeUU()
{
	if (mShowText)
	{
		// Create data stream to hold message text
		long txt_len = ::strlen(mShowText);

		LDataStream msg_txt((char*) mShowText, txt_len);

		// Create progress dialog
#if __framework == __powerplant
		CBalloonDialog	theHandler(paneid_ProgressDialog, this);
		CProgressDialog* progress = (CProgressDialog*) theHandler.GetDialog();

		// Get the progress description
		cdstring status;
		status.FromResource("Alerts::Message::DecodeUU");
		progress->SetDescriptor(LStr255(status));
		theHandler.StartDialog();
#else
		CProgress progress1;
		CProgress* progress = &progress1;
#endif

		// Create full file stream
		CFullFileStream* aFile = NULL;

		try
		{
#if __framework == __powerplant
			// Just create new stream
			PPx::FSObject aSpec;
			aFile = new CFullFileStream(aSpec);
#else
			aFile = new CFullFileStream;
#endif

			// Create filter
			CUUFilter filter(&msg_txt, progress);
			filter.SetStream(aFile);
			filter.PutBytes(mShowText, txt_len);
		}
		catch(...)
		{
			CLOG_LOGCATCH(...);
		}
		delete aFile;
	}
}

// Verify/decrypt embedded message when user asks for it
void CMessageWindow::OnMessageVerifyDecrypt()
{
	// Only do if message exists
	if (!mItsMsg)
		return;

	mItsMsg->MakeCryptoInfo();
	mItsMsg->GetCryptoInfo()->SetUserAsked(true);
	mItsMsg->GetCryptoInfo()->SetError(cdstring::null_str);
	DoVerifyDecrypt();
}

// Verify/decrypt embedded message
void CMessageWindow::DoVerifyDecrypt()
{
	// Only do if message exists
	if (!mItsMsg)
		return;

	try
	{
		// Look for security plugin
		if (CPluginManager::sPluginManager.HasSecurity())
		{
			CAttachment* old_body = mItsMsg->GetBody();
			CAttachment* old_parent = mCurrentPart ? mCurrentPart->GetParent() : NULL;
			mItsMsg->MakeCryptoInfo();
			if (CSecurityPlugin::VerifyDecryptPart(mItsMsg, mCurrentPart, *mItsMsg->GetCryptoInfo()))
			{
				// Only do if message still exists
				if (!mItsMsg)
					return;

				// Look for change in message body
				if (mItsMsg->GetBody() != old_body)
					// reset Entire message
					SetMessage(mItsMsg);
				else if (mCurrentPart && (mCurrentPart->GetParent() != old_parent))
				{
					// Decrypted text is in a new part next to the current one
					CAttachment* decrypted = mCurrentPart->GetParent()->GetParts()->back();
					SetMessage(mItsMsg);
					ShowPart(decrypted);
				}
				else if (mCurrentPart)
				{
					// Reset text pointer
					mShowText = mCurrentPart->GetData();

					// Do charset conversion to utf8
					Text2UTF16(mCurrentPart->GetTextCharset());

					ResetText();
				}

				// Do notification
				if (mItsMsg->GetCryptoInfo()->GetDidSignature() && mItsMsg->GetCryptoInfo()->GetSignatureOK())
					CPreferences::sPrefs->mVerifyOKNotification.GetValue().DoNotification("UI::Message::MessageVerifyOK");
			}
		
			if (mItsMsg)
			{
				// Show the secure info pane
				SetSecretPane();
			}
		}
	}
	catch(CNetworkException& ex)
	{
		CLOG_LOGCATCH(CNetworkException&);

		// Must throw out if disconnected/reconnected and window close
		if (ex.disconnected() || ex.reconnected())
		{
			CLOG_LOGRETHROW;
			throw;
		}
	}
	catch (...)
	{
		CLOG_LOGCATCH(...);
	}
}

// Mark this message as junk or not junk and move it
void CMessageWindow::OnMessageJunk()
{
	// Only do if message exists
	if (!mItsMsg)
		return;

	CMbox* mbox = mItsMsg->GetMbox();
	CMbox* move_to = mbox->GetJunkMoveTo();
	NMessage::EFlags flag = mbox->MarksNotJunk(mItsMsg->IsJunk()) ? NMessage::eNotJunk : NMessage::eJunk;

	if (!mItsMsg->HasFlag(flag))
		mItsMsg->ChangeFlags(flag, true);

	// Make sure an explicit move is always done
	if (mItsMsg && move_to && (move_to != mbox))
		CopyThisMessage(move_to, !CPreferences::sPrefs->deleteAfterCopy.GetValue());
}

// Look for change in phishing state (RFC 9051)
void CMessageWindow::CheckPhishing()
{
	bool phishing = mItsMsg && mItsMsg->IsJunk() && mItsMsg->IsPhishing();
	if (mItsMsg && (phishing != mText->GetWarnLinks()))
	{
		mText->SetWarnLinks(phishing);
		SetSecretPane();
	}
}

// Delete the message and then the window
void CMessageWindow::OnMessageDelete()
{
	// Only do if message exists
	if (!mItsMsg)
		return;

	// Is it already deleted?
	if (mItsMsg->IsDeleted())
	{
		// Undelete message
		mItsMsg->ChangeFlags(NMessage::eDeleted, false);
		MessageChanged();
	}
	else
	{
		// Delete the message
		mItsMsg->ChangeFlags(NMessage::eDeleted, true);
	}
}

void CMessageWindow::OnViewAs(EView view)
{
	// Look for switch into/out of raw mode
	if ((mParsing == eViewAsRaw) ^ (view == eViewAsRaw))
	{
		if (view == eViewAsRaw)
		{
			// Read in raw text - handle cancel or failure
			if (!ShowRawBody())
			{
				// Set view back to what it was
				view = mParsing;
				
				// Whoever calls this method must reset the popup to its original value
			}
		}
		else
			mRawUTF16Text.reset(NULL);
	}

	mParsing = view;
	ResetText();
}

// Increase displayed font size
void CMessageWindow::OnIncreaseFont()
{
	// Bump up and reset the text
	mFontScale++;
	ResetFontScale();
	ResetText();
}

// Decrease displayed font size
void CMessageWindow::OnDecreaseFont()
{
	// Bump down and reset the text
	mFontScale--;
	ResetFontScale();
	ResetText();
}

// Change quotes on display
void CMessageWindow::OnQuoteDepth(EQuoteDepth quote)
{
	long new_depth = 0;
	
	switch(quote)
	{
	case eQuoteDepth_All:
		new_depth = -1;
		break;
	case eQuoteDepth_No:
		new_depth = 0;
		break;
	case eQuoteDepth_1:
		new_depth = 1;
		break;
	case eQuoteDepth_2:
		new_depth = 2;
		break;
	case eQuoteDepth_3:
		new_depth = 3;
		break;
	case eQuoteDepth_4:
		new_depth = 4;
		break;
	}

	// Look for change in depth
	if (mQuoteDepth != new_depth)
	{
		mQuoteDepth = new_depth;
		ResetText();
	}
}

// Read in raw body
bool CMessageWindow::ShowRawBody()
{
	// If raw text exists, just use that
	if (!mItsMsg || mRawUTF16Text.get())
		return true;

	// Check message size first
	if (!CMailControl::CheckSizeWarning(mItsMsg, true))
		return false;

	// Read in raw text
	std::ostrstream out;
	mItsMsg->GetRawBody(out);
	
	// Convert to UTF16 and grab the data
	cdustring uout(out.str());
	out.freeze(false);
	mRawUTF16Text.reset(uout.release());
	
	return true;
}
