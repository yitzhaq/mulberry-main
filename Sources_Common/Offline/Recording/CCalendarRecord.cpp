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


// Source for an Mail Record class

#include "CCalendarRecord.h"

#include "CLocalCommon.h"
#include "CCalendarProtocol.h"
#include "CCalendarStoreNode.h"
#include "CErrorHandler.h"
#include "CLog.h"
#include "CNetworkException.h"
#include "CRFC822.h"
#include "CUnicodeStdLib.h"

#include "CICalendar.h"

#include <memory>

CCalendarRecord::CCalendarRecord()
{
	mPlayRemote = NULL;
	mPlayLocal = NULL;
}

#pragma mark ____________________________Calendar actions

void CCalendarRecord::Create(const calstore::CCalendarStoreNode& node)
{
	// Only if allowed
	if (!mRecord.IsSet(eCreate))
		return;

	push_back(new CCalendarAction(CCalendarAction::eCreate, mCurrentID, node));
}

void CCalendarRecord::Delete(const calstore::CCalendarStoreNode& node)
{
	// Only if allowed
	if (!mRecord.IsSet(eDelete))
		return;

	push_back(new CCalendarAction(CCalendarAction::eDelete, mCurrentID, node));
}

void CCalendarRecord::Rename(const calstore::CCalendarStoreNode& node, const cdstring& newname)
{
	// Only if allowed
	if (!mRecord.IsSet(eRename))
		return;

	push_back(new CCalendarAction(CCalendarAction::eRename, mCurrentID, node, newname));
}

void CCalendarRecord::Change(const calstore::CCalendarStoreNode& node)
{
	// Only if allowed
	if (!mRecord.IsSet(eChange))
		return;

	push_back(new CCalendarAction(CCalendarAction::eChange, mCurrentID, node));
}

#pragma mark ____________________________Playback

// Playback processing
bool CCalendarRecord::Playback(calstore::CCalendarProtocol* remote, calstore::CCalendarProtocol* local)
{
	// Check for forced logging
	bool log_created = false;
	std::unique_ptr<cdofstream> fout;
	if (!mLog && CLog::AllowPlaybackLog())
	{
		cdstring temp_name = mDescriptor + ".log";
		fout.reset(new cdofstream(temp_name, std::ios_base::out | std::ios_base::trunc | std::ios_base::binary));
		SetLog(fout.get());
		log_created = true;
	}


	bool clone_opened = false;
	bool result = true;

	try
	{
		if (mLog)
		{
			*mLog << os_endl << os_endl << "----" << os_endl;
			*mLog << "Starting Calendar Playback: " << CRFC822::GetRFC822Date() << os_endl << std::flush;
		}

		// Read in the entire journal
		Open();
		if (mLog)
			*mLog << "Opened Playback log: " << mDescriptor << os_endl << std::flush;

		// Compact the playback to minimise operations
		CompactPlayback();

		if (size())
		{
			// Open main connection
			remote->Open();
			remote->Logon();

			if (mLog)
				*mLog << "Opened remote server: " << remote->GetAccountName() << os_endl << std::flush;
		}

		// Cache useful items
		mPlayRemote = remote;
		mPlayLocal = local;

		// Now run the play back
		while(size())
		{
			// Play the top item
			PlaybackItem(*static_cast<CCalendarAction*>(*begin()));

			// Done with top element
			erase(begin());
		}
	}
	catch (...)
	{
		CLOG_LOGCATCH(...);

		// Playback failed for some reason
		result = false;
	}

	// Close remote connection
	if (remote->IsOpen() && mLog)
		*mLog << "Closed remote server: " << remote->GetAccountName() << os_endl << std::flush;
	remote->Close();

	// If no failure clear out the file
	if (result)
	{
		// Clear it out
		clear();
		mNextID = 1;

		// Close and delete record file
		mStream.close();
		::remove_utf8(mDescriptor);

		if (mLog)
			*mLog << "Closed Playback log (cleared): " << mDescriptor << os_endl << std::flush;
	}
	else
	{
		// Never remove anything later as it may have changed on the server by then
		RemoveDeletes(remote->GetDirDelim());

		// Keep remaining items and leave the record open as more can be added while still disconnected
		bool written = Rewrite();

		if (mLog)
			*mLog << (written ? "Kept Playback log: " : "Could not write Playback log: ") << mDescriptor << os_endl << std::flush;

		CErrorHandler::PutStopAlertRsrcStr("Alerts::Playback::NOT_SENT", remote->GetAccountName());
	}

	if (mLog)
		*mLog << os_endl << (result ? "Playback complete (no error): " : "Playback complete (error): ") << CRFC822::GetRFC822Date() << os_endl << os_endl << std::flush;

	if (log_created)
		SetLog(NULL);

	return result;
}

void CCalendarRecord::PlaybackItem(CCalendarAction& action)
{
	try
	{
		switch(action.GetAction())
		{

		// Addressbook actions
		case CCalendarAction::eCreate:
			Playback_Create(action);
			break;

		case CCalendarAction::eDelete:
			Playback_Delete(action);
			break;

		case CCalendarAction::eRename:
			Playback_Rename(action);
			break;

		case CCalendarAction::eChange:
			Playback_Change(action);
			break;

		default:;
		}
	}
	catch (CNetworkException& ex)
	{
		CLOG_LOGCATCH(CNetworkException&);

		// Throw up if connection went down so that this and the remaining items are kept
		// NB A change only opens the calendar to sync it, which happens again when it is next opened
		if ((ex.disconnected() || ex.reconnected()) && (action.GetAction() != CCalendarAction::eChange))
		{
			CLOG_LOGRETHROW;
			throw;
		}
	}
	catch (...)
	{
		CLOG_LOGCATCH(...);

		// Fail silently for now
	}
}

void CCalendarRecord::Playback_Create(CCalendarAction& action)
{
	try
	{
		// Create temp remote object
		std::unique_ptr<calstore::CCalendarStoreNode> node(new calstore::CCalendarStoreNode(mPlayRemote, mPlayRemote->GetStoreRoot(), action.GetCalendarAction().mIsDir, false, false, action.GetCalendarAction().mName));

		// Create on server
		mPlayRemote->CreateCalendar(*node.get());

		if (mLog)
			*mLog << "  Create Calendar: " << action.GetCalendarAction().mName << " succeeded" << os_endl << std::flush;
	}
	catch (...)
	{
		CLOG_LOGCATCH(...);

		if (mLog)
			*mLog << "  Create Calendar: " << action.GetCalendarAction().mName << " failed" << os_endl << std::flush;
		
		CLOG_LOGRETHROW;
		throw;
	}
}

void CCalendarRecord::Playback_Delete(CCalendarAction& action)
{
	try
	{
		// Create temp remote object
		std::unique_ptr<calstore::CCalendarStoreNode> node(new calstore::CCalendarStoreNode(mPlayRemote, mPlayRemote->GetStoreRoot(), action.GetCalendarAction().mIsDir, false, false, action.GetCalendarAction().mName));

		// Delete on server
		mPlayRemote->DeleteCalendar(*node.get());

		if (mLog)
			*mLog << "  Delete Calendar: " << action.GetCalendarAction().mName << " succeeded" << os_endl << std::flush;
	}
	catch (...)
	{
		CLOG_LOGCATCH(...);

		if (mLog)
			*mLog << "  Delete Calendar: " << action.GetCalendarAction().mName << " failed" << os_endl << std::flush;
		
		CLOG_LOGRETHROW;
		throw;
	}
}

void CCalendarRecord::Playback_Rename(CCalendarAction& action)
{
	try
	{
		// Create temp remote object
		std::unique_ptr<calstore::CCalendarStoreNode> node(new calstore::CCalendarStoreNode(mPlayRemote, mPlayRemote->GetStoreRoot(), action.GetCalendarActionRename().first.mIsDir, false, false, action.GetCalendarActionRename().first.mName));

		// Rename on server
		mPlayRemote->RenameCalendar(*node.get(), action.GetCalendarActionRename().second);

		if (mLog)
			*mLog << "  Rename Calendar from: " << action.GetCalendarActionRename().first.mName <<
					" to: " << action.GetCalendarActionRename().second << " succeeded" << os_endl << std::flush;
	}
	catch (...)
	{
		CLOG_LOGCATCH(...);

		if (mLog)
			*mLog << "  Rename Calendar from: " << action.GetCalendarActionRename().first.mName <<
					" to: " << action.GetCalendarActionRename().second << " failed" << os_endl << std::flush;
		
		CLOG_LOGRETHROW;
		throw;
	}
}

void CCalendarRecord::Playback_Change(CCalendarAction& action)
{
	std::unique_ptr<calstore::CCalendarStoreNode> node;
	std::unique_ptr<iCal::CICalendar> cal;

	try
	{
		// Create temp node and calendar
		node.reset(new calstore::CCalendarStoreNode(mPlayRemote, mPlayRemote->GetStoreRoot(), action.GetCalendarAction().mIsDir, false, false, action.GetCalendarAction().mName));
		cal.reset(new iCal::CICalendar);
		node->SetCalendar(cal.get());

#if 0
		// Read in calendar from local store
		mPlayLocal->ReadFullCalendar(*node.get(), *cal.get());

		// Write to server (will result in sync if required)
		mPlayRemote->WriteFullCalendar(*node.get(), *cal.get());

		// Write back to local store since changes have been propagated
		mPlayLocal->WriteFullCalendar(*node.get(), *cal.get());
#else
		// Just opening the calendar will cause sync
		mPlayRemote->OpenCalendar(*node.get(), *cal.get());
#endif

		// Clean-up
		node->SetCalendar(NULL);

		if (mLog)
			*mLog << "  Change Calendar: " << action.GetCalendarAction().mName << " succeeded" << os_endl << std::flush;
	}
	catch (...)
	{
		CLOG_LOGCATCH(...);

		if (mLog)
			*mLog << "  Change Calendar: " << action.GetCalendarAction().mName << " failed" << os_endl << std::flush;
		
		// Clean-up
		if (node.get() != NULL)
			node->SetCalendar(NULL);

		CLOG_LOGRETHROW;
		throw;
	}
}

// Remove deletes that were not done, and all actions after them that would now act on the item still on the server
void CCalendarRecord::RemoveDeletes(char dir_delim)
{
	cdstrset names;
	for(iterator iter = begin(); iter != end(); )
	{
		const CCalendarAction* action = static_cast<const CCalendarAction*>(*iter);
		bool rename = (action->GetAction() == CCalendarAction::eRename);
		if ((action->GetAction() == CCalendarAction::eDelete) || SharesName(names, action->GetCalendarName(), dir_delim) ||
			(rename && SharesName(names, action->GetCalendarActionRename().second, dir_delim)))
		{
			names.insert(action->GetCalendarName());
			if (rename)
				names.insert(action->GetCalendarActionRename().second);
			iter = erase(iter);
		}
		else
			iter++;
	}
}

// Playback processing
void CCalendarRecord::CompactPlayback()
{
	// I don't know what to do here yet
	
	// Step 1: compact all change actions into one
	CompactChange();

	// Step 2: remove all non-create actions on the same calendar prior to a delete
	// 			and remove all actions if create/delete pair exists
	CompactDelete();
}

// Compact multiple changes into one
void CCalendarRecord::CompactChange()
{
	for(iterator iter1 = begin(); iter1 != end(); iter1++)
	{
		CCalendarAction* action1 = static_cast<CCalendarAction*>(*iter1);
		if (action1->GetAction() != CCalendarAction::eChange)
			continue;
		for(iterator iter2 = iter1 + 1; iter2 != end(); iter2++)
		{
			CCalendarAction* action2 = static_cast<CCalendarAction*>(*iter2);
			if (action1->GetCalendarName() == action2->GetCalendarName())
			{
				// Later changes are to another calendar if this one is deleted, renamed or created again
				if (action2->GetAction() != CCalendarAction::eChange)
					break;

				// Remove the duplicate
				erase(iter2);
				iter2--;
			}
		}
	}

	if (mLog)
		*mLog << "  Compacting Playback log: multiple changes." << os_endl << std::flush;

	if (CLog::AllowPlaybackLog() && CLog::AllowAuthenticationLog())
	{
		cdofstream fout(mDescriptor + "1.txt");
		WriteItemsToStream(fout, true);
	}
}

// Compact actions when delete is present
void CCalendarRecord::CompactDelete()
{
	for(iterator iter1 = begin(); iter1 != end(); iter1++)
	{
		CCalendarAction* action1 = static_cast<CCalendarAction*>(*iter1);

		// Only processing delete actions after the first one
		if ((action1->GetAction() != CCalendarAction::eDelete) || (iter1 == begin()))
			continue;
		
		// Look at all previous ones back to the beginning
		for(iterator iter2 = iter1 - 1; iter2 != begin(); iter2--)
		{
			CCalendarAction* action2 = static_cast<CCalendarAction*>(*iter2);

			// Earlier ones are for another calendar if this one got its name later
			if ((action2->GetAction() == CCalendarAction::eRename) && (action1->GetCalendarName() == action2->GetCalendarActionRename().second))
				break;

			// Only worried about ones on the same calendar
			if (action1->GetCalendarName() == action2->GetCalendarName())
			{
				// If we have a create operation then delete that and the delete delete action
				// and stop processing this one
				if (action2->GetAction() == CCalendarAction::eCreate)
				{
					erase(iter1);
					iter1--;
					erase(iter2);
					iter1--;
					break;
				}
				// Remove any change operations as they are pointless when the calendar is being deleted at the end
				else if (action2->GetAction() == CCalendarAction::eChange)
				{
					erase(iter2);
					iter1--;
				}
				// Earlier ones are for another calendar if that was renamed or deleted
				else
					break;
			}
		}
	}

	if (mLog)
		*mLog << "  Compacting Playback log: no actions before delete." << os_endl << std::flush;

	if (CLog::AllowPlaybackLog() && CLog::AllowAuthenticationLog())
	{
		cdofstream fout(mDescriptor + "2.txt");
		WriteItemsToStream(fout, true);
	}
}

#pragma mark ____________________________Stream Ops

#if __dest_os == __mac_os || __dest_os == __mac_os_x
OSType CCalendarRecord::GetMacFileType() const
{
	return cMailboxRecordType;
}
#endif

CRecordableAction* CCalendarRecord::NewAction() const
{
	return new CCalendarAction();
}
