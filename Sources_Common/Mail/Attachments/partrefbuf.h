/*
    Copyright (c) 2026 Mulberry contributors. All rights reserved.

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


// Header for stream buffer that can refer to parts already on a server instead of holding their data

#ifndef __PARTREFBUF__MULBERRY__
#define __PARTREFBUF__MULBERRY__

#include <sstream>

class CAttachment;
class CMessage;

class partrefbuf : public std::stringbuf
{
public:
	partrefbuf() : std::stringbuf(std::ios_base::out) {}
	virtual ~partrefbuf() {}

	// Returns false if the data must be written, attach is NULL for the entire message
	virtual bool AddPart(const CMessage* msg, const CAttachment* attach) = 0;
};

#endif
