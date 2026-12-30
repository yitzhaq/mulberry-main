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

#include "CActionRecorder.h"

#include "CLocalCommon.h"
#include "CUnicodeStdLib.h"

#include <cstring>

 
CActionRecorder::CActionRecorder()
{
	mRecording = false;
	mStartRecord = 0;
	mNextID = 1;
	mCurrentID = 0;
	
	mLog = NULL;
}

CActionRecorder::~CActionRecorder()
{
	if (mLog)
		*mLog << std::flush;
	mLog = NULL;
}

unsigned long CActionRecorder::GetNextID()
{
	// Must block
	cdmutex::lock_cdmutex _lock(_mutex);

	// Bump it
	mNextID++;

	// Write next ID
	mStream.seekp(0, std::ios_base::beg);
	mStream.write(reinterpret_cast<const char*>(&mNextID), sizeof(uint32_t));

	return mNextID - 1;
}

#pragma mark ____________________________Stream Ops

void CActionRecorder::Open()
{
	// Must block
	cdmutex::lock_cdmutex _lock(_mutex);

	// Only bother if not open
	if (mStream.is_open())
		return;

#if __dest_os == __mac_os || __dest_os == __mac_os_x
	StCreatorType file(cMulberryCreator, GetMacFileType());
#endif

	// Open the file stream and read in any existing items
	mStream.open(mDescriptor, std::ios_base::in | std::ios_base::out | std::ios_base::binary);
	if (mStream.fail())
		mStream.open(mDescriptor, std::ios_base::in | std::ios_base::out | std::ios_base::trunc | std::ios_base::binary);

	// Move to beginning of stream
	mStream.seekg(0, std::ios_base::beg);

	// See if empty file
	if ((mStream.peek() == EOF) || mStream.fail())
	{
		// Clear error
		mStream.clear();

		// Write next ID at start of file
		mStream.seekp(0, std::ios_base::beg);
		mStream.write(reinterpret_cast<const char*>(&mNextID), sizeof(uint32_t));

		// Go back to beginning for input
		mStream.seekg(0, std::ios_base::beg);
	}

	// Get next ID
	mStream.read(reinterpret_cast<char*>(&mNextID), sizeof(uint32_t));

	// Read actions from stream
	ReadItemsFromStream(mStream, 0);
}

void CActionRecorder::Close()
{
	// Must block
	cdmutex::lock_cdmutex _lock(_mutex);

	// Write next ID
	mStream.seekp(0, std::ios_base::beg);
	mStream.write(reinterpret_cast<const char*>(&mNextID), sizeof(uint32_t));

	mStream.close();
}

// Write out entire record again
bool CActionRecorder::Rewrite()
{
	// Must block
	cdmutex::lock_cdmutex _lock(_mutex);

#if __dest_os == __mac_os || __dest_os == __mac_os_x
	StCreatorType file(cMulberryCreator, GetMacFileType());
#endif

	// Transactional write
	cdstring temp(mDescriptor);
	temp += ".tmp";
	{
		cdofstream os(temp, std::ios_base::out | std::ios_base::trunc | std::ios_base::binary);

		// Add next id tag at start
		os.write(reinterpret_cast<const char*>(&mNextID), sizeof(uint32_t));
		WriteItemsToStream(os);

		// Keep the existing file if this one could not be written, and try again with the next action
		os.close();
		if (os.fail())
		{
			::remove_utf8(temp);
			mStream.setstate(std::ios_base::failbit);
			return false;
		}
	}

	// Remove old and rename the new
	if (mStream.is_open())
		mStream.close();
	bool replaced = (::replace_file(temp, mDescriptor) == 0);
	if (!replaced)
		::remove_utf8(temp);

	// Use the new one from now on
	mStream.clear();
	mStream.open(mDescriptor, std::ios_base::in | std::ios_base::out | std::ios_base::binary);

	// Try again with the next action if that did not work
	if (!replaced)
		mStream.setstate(std::ios_base::failbit);
	return !mStream.fail();
}

// Clear out the entire record
void CActionRecorder::Discard()
{
	// Must block
	cdmutex::lock_cdmutex _lock(_mutex);

	clear();
	mNextID = 1;

	// Close and delete record file
	mStream.close();
	if ((::remove_utf8(mDescriptor) != 0) && ::fileexists(mDescriptor))
	{
		// Empty it as the actions must not be played again
		cdofstream os(mDescriptor, std::ios_base::out | std::ios_base::trunc | std::ios_base::binary);
	}
}

// See whether name is one of these, inside one of them, or contains one of them
bool CActionRecorder::SharesName(const cdstrset& names, const cdstring& name, char dir_delim)
{
	for(cdstrset::const_iterator iter = names.begin(); iter != names.end(); iter++)
	{
		const cdstring& outer = ((*iter).length() < name.length()) ? *iter : name;
		const cdstring& inner = ((*iter).length() < name.length()) ? name : *iter;
		if (!outer.empty() && (::strncmp(outer.c_str(), inner.c_str(), outer.length()) == 0) &&
			((outer.length() == inner.length()) || (outer[outer.length() - 1] == dir_delim) || (inner[outer.length()] == dir_delim)))
			return true;
	}

	return false;
}

void CActionRecorder::StartRecording(unsigned long id)
{
	// Must lock at start of entire record operation
	_mutex.acquire();

	mCurrentID = id;
	mStartRecord = size();
}

void CActionRecorder::StopRecording()
{
	// Now push out all new items
	if (mStartRecord != size())
	{
		// Always seek to end of file
		mStream.seekp(0, std::ios_base::end);

		// Write out new items
		for(const_iterator iter = begin() + mStartRecord; iter != end(); iter++)
			(*iter)->WriteToStream(mStream);

		mStream << std::flush;

		// Items are still in memory so try the entire record if the new ones could not be added
		if (mStream.fail())
			Rewrite();
	}

	mCurrentID = 0;

	// Now remove the lock
	_mutex.release();
}

void CActionRecorder::WriteItemsToStream(std::ostream& out, bool text) const
{
	// Write each action to stream
	for(const_iterator iter = begin(); iter != end(); iter++)
		(*iter)->WriteToStream(out, text);
}

void CActionRecorder::ReadItemsFromStream(std::istream& in, unsigned long vers)
{
	clear();

	while(true)
	{
		// See if end
		if ((in.peek() == EOF) || in.fail())
		{
			in.clear();
			break;
		}

		// Read in an action
		CRecordableAction* new_action = NewAction();
		new_action->ReadFromStream(in, vers);
		push_back(new_action);
	}
}
