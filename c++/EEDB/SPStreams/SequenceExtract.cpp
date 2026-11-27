/* $Id: SequenceExtract.cpp,v 1.3 2026/10/17 01:39:53 severin Exp $ */

/***

NAME - EEDB::SPStreams::SequenceExtract

SYNOPSIS

DESCRIPTION

A feature emitter which scans the genomic sequence for motif site patterns. 
Algorithm is based on PWM matric and the MATCH scoring method, but can be configured to search for 
string literals, IUPAC strings or PWM motifs.
General purpose site searching tool which can be configured for everything from:
 restriction sites
 Cas9 sites
 Transcription-factor binding sites

CONTACT

Jessica Severin <severin@gsc.riken.jp>

LICENSE

 * Software License Agreement (BSD License)
 * ZENBU system
 * copyright (c) 2007-2017 Jessica Severin RIKEN
 * All rights reserved.
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the distribution.
 *     * Neither the name of Jessica Severin RIKEN OSC nor the
 *       names of its contributors may be used to endorse or promote products
 *       derived from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS ''AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL COPYRIGHT HOLDERS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

APPENDIX

The rest of the documentation details each of the object methods. Internal methods are usually preceded with a _

***/


#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <string>
#include <stdarg.h>
#include <rapidxml.hpp>  //rapidxml must be include before boost
#include <boost/algorithm/string.hpp>
#include <EEDB/Experiment.h>
#include <EEDB/Symbol.h>
#include <EEDB/SPStream.h>
#include <EEDB/SPStreams/SequenceExtract.h>
#include <EEDB/WebServices/WebBase.h>

using namespace std;
using namespace MQDB;

const char*  EEDB::SPStreams::SequenceExtract::class_name = "EEDB::SPStreams::SequenceExtract";

//call out functions
//function prototypes
MQDB::DBObject*  _spstream_sequenceextract_next_in_stream_func(EEDB::SPStream* node) {
  return ((EEDB::SPStreams::SequenceExtract*)node)->_next_in_stream();
}
bool _spstream_sequenceextract_stream_by_named_region_func(EEDB::SPStream* node, string assembly_name, string chrom_name, long int start, long int end) {
  return ((EEDB::SPStreams::SequenceExtract*)node)->_stream_by_named_region(assembly_name, chrom_name, start, end);
}
void _spstream_sequenceextract_reset_stream_node_func(EEDB::SPStream* node) {
  ((EEDB::SPStreams::SequenceExtract*)node)->_reset_stream_node();
}
void _spstream_sequenceextract_stream_clear_func(EEDB::SPStream* node) {
  ((EEDB::SPStreams::SequenceExtract*)node)->_stream_clear();
}
void _spstream_sequenceextract_delete_func(MQDB::DBObject *obj) {
  delete (EEDB::SPStreams::SequenceExtract*)obj;
}
string _spstream_sequenceextract_display_desc_func(MQDB::DBObject *obj) {
  return ((EEDB::SPStreams::SequenceExtract*)obj)->_display_desc();
}
void _spstream_sequenceextract_xml_func(MQDB::DBObject *obj, string &xml_buffer) {
  ((EEDB::SPStreams::SequenceExtract*)obj)->_xml(xml_buffer);
}


EEDB::SPStreams::SequenceExtract::SequenceExtract() {
  init();
}

EEDB::SPStreams::SequenceExtract::~SequenceExtract() {
  if(_region_chrom != NULL) { _region_chrom->release(); }
  if(_feature_source != NULL) { _feature_source->release(); }
  _region_chrom   = NULL;
  _feature_source = NULL;
}

void EEDB::SPStreams::SequenceExtract::init() {
  EEDB::SPStream::init();
  _classname      = EEDB::SPStreams::SequenceExtract::class_name;
  _module_name    = "SequenceExtract";

  _source_stream   = NULL;
  _search_strand   = '='; //both
  
  _current_strand = '+';
  _current_start  = -1;
  _current_count  = 1;
  _region_start   = -1;
  _region_end     = -1;
  _region_chrom   = NULL;
  
  _sequence_start = -1;
  
  _feature_source = new EEDB::FeatureSource();
  _feature_source->name("site_search_emitter");
  _feature_source->category("dynamic");
 
  //function pointer code
  _funcptr_delete                   = _spstream_sequenceextract_delete_func;
  _funcptr_display_desc             = _spstream_sequenceextract_display_desc_func;
  _funcptr_xml                      = _spstream_sequenceextract_xml_func;
  _funcptr_simple_xml               = _spstream_sequenceextract_xml_func;
 
  _funcptr_next_in_stream           = _spstream_sequenceextract_next_in_stream_func;
  _funcptr_reset_stream_node        = _spstream_sequenceextract_reset_stream_node_func;
  _funcptr_stream_clear             = _spstream_sequenceextract_stream_clear_func;
  _funcptr_stream_by_named_region   = _spstream_sequenceextract_stream_by_named_region_func;
}

string EEDB::SPStreams::SequenceExtract::_display_desc() {
  return "SequenceExtract";
}

string EEDB::SPStreams::SequenceExtract::display_contents() {
  return display_desc();
}


/******************************************************************************/


void EEDB::SPStreams::SequenceExtract::_xml(string &xml_buffer) {
  char buffer[256];
  _xml_start(xml_buffer);  //from superclass

  snprintf(buffer, 256, "<strand>%c</strand>", _search_strand);
  xml_buffer.append(buffer);

  _xml_end(xml_buffer);  //from superclass
}


EEDB::SPStreams::SequenceExtract::SequenceExtract(void *xml_node) {
  //constructor using a rapidxml <spstream> description
  init();
  if(xml_node==NULL) { return; }

  rapidxml::xml_node<>      *root_node = (rapidxml::xml_node<>*)xml_node;
  rapidxml::xml_node<>      *node;

  if(string(root_node->name()) != "spstream") { return; }

  if((node = root_node->first_node("strand")) != NULL) {
    output_strand(node->value());
  }
}


////////////////////////////////////////////////////////////////////////////
// Instance methods
////////////////////////////////////////////////////////////////////////////


void  EEDB::SPStreams::SequenceExtract::output_strand(string value) {
  if((value == "=") or (value == "both") or (value==" "))      { _search_strand = '='; }
  if((value == "pos") or (value=="+") or (value=="sense"))     { _search_strand = '+'; }
  if((value == "neg") or (value=="-") or (value=="antisense")) { _search_strand = '-'; }
}


////////////////////////////////////////////////////////////////////////////
//
// override method for subclasses which will
// do all the work
//
///////////////////////////////////////////////////////////////////////////


void  EEDB::SPStreams::SequenceExtract::_reset_stream_node() {
  _current_start  = -1;
  _current_count  = 1;
  _region_start   = -1;
  _region_end     = -1;
  _current_strand = '+';
  _sequence_start = -1;
  _sequence.clear();
  if(_region_chrom != NULL) { _region_chrom->release(); }
  _region_chrom   = NULL;
}


void EEDB::SPStreams::SequenceExtract::_stream_clear() {
  _current_start  = -1;
  _current_count  = 1;
  _region_start   = -1;
  _region_end     = -1;
  _current_strand = '+';
  _sequence_start = -1;
  _sequence.clear();
  if(_region_chrom != NULL) { _region_chrom->release(); }
  _region_chrom   = NULL;
}


bool EEDB::SPStreams::SequenceExtract::_stream_by_named_region(string assembly_name, string chrom_name, long int start, long int end) {
  //fprintf(stderr, "SequenceExtract::_stream_by_named_region %s :: %s :%ld - %ld\n", assembly_name.c_str(), chrom_name.c_str(), start, end);
  EEDB::Assembly *asmb = EEDB::Assembly::cache_get_assembly(assembly_name);
  if(!asmb) {
    fprintf(stderr, "failed to get Assembly\n");
    EEDB::WebServices::WebBase::global_parameters["error_message"] += "unable to get assembly[" + assembly_name + "]\n";
    return false;
  }
  
  _region_chrom = asmb->get_chrom(chrom_name);
  if(!_region_chrom) {
    EEDB::WebServices::WebBase::global_parameters["error_message"] += "unable to get assembly[" + assembly_name + "]  chrom["+chrom_name+"]\n";
    return false;
  }
  _region_chrom->retain();
  
  if(start < 0) { start = 1; }
  
  // _current_strand = '+';
  // if(_search_strand == '-') {
  //   _current_strand = '-';
  // }
  // _current_start = start;

  _region_start  = start;
  _region_end    = end;

  _sequence_start = -1;
  _sequence.clear();

  return source_stream()->stream_by_named_region(assembly_name, chrom_name, start, end);
}


MQDB::DBObject* EEDB::SPStreams::SequenceExtract::_next_in_stream() {
  if(_source_stream == NULL) { return NULL; }

  MQDB::DBObject *obj;
  while((obj = _source_stream->next_in_stream()) != NULL) {

    //non-features on the primary source stream are just passed through this module
    if(obj->classname() != EEDB::Feature::class_name) {
      return obj;
    }

    _process_feature((EEDB::Feature*)obj);
    return obj;
  }

  // input stream is empty so done
  return NULL;
}



bool  EEDB::SPStreams::SequenceExtract::_process_feature(EEDB::Feature *feature) {
  if(!feature) { return false; }
  //fprintf(stderr, "SequenceExtract::_process_feature  %s\n", feature->chrom_location().c_str());

  if(!_load_next_sequence(feature->chrom_start(), feature->chrom_end())) { return false; }

  //_sequence and _sequence_start are now valid so just extract what we need

  long offset = feature->chrom_start() - _sequence_start;
  long len    = feature->chrom_end() - feature->chrom_start() + 1;

  if(offset<0) {
    fprintf(stderr, "ERROR SequenceExtract::_process_feature offset %ld\n", offset);
    return false;
  }

  string seq = _sequence.substr(offset, len);

  if(feature->strand()=='-') {
    //do rev-complement
    std::reverse(seq.begin(), seq.end());
    string::iterator it1;
    string rosette1 ="acgtrymkswhbvdnxACGTRYMKSWHBVDNX";
    string rosette2 ="tgcayrkmswdvbhnxTGCAYRKMSWDVBHNX";
    for(it1=seq.begin(); it1!=seq.end(); it1++) {
      size_t found = rosette1.find(*it1);
      if (found!=std::string::npos) {
        *it1 = rosette2[found];
      }
    }
  }

  //fprintf(stderr, "feature seq: offset %ld, len %ld, seq[%s]\n", offset, len, seq.c_str());

  feature->metadataset()->add_tag_data("genome_sequence", seq);
  return true;
}


bool  EEDB::SPStreams::SequenceExtract::_load_next_sequence(long start, long end) {
  //make sure the _sequence and _sequence_start are loaded to overlap this region
  //actual _sequence loaded will be much larger to reduce the number of database queries pulling sequence

  if(start < 0 || end < 0) { return false; }

  if((_sequence_start >0) && (start >= _sequence_start) && (end <=  _sequence_start + (long)_sequence.length() - 1)) {
    //sequence in memory covers query region
    return true;
  }

  if(end -1 > _region_chrom->chrom_length()) {
    //end extends beyond chromosome length so unable to extract whole sequence
    return false;
  }

  //if((_sequence_start >0) &&
  //   ((start + _pw_matrix.size() + 1) < (_sequence_start + _sequence.length() - 1))) {
  //  return;
  //}

  long max_len = 50000;
  long seq_len = max_len;
  if(_region_end>0) { seq_len = _region_end - start +1; }
  if(seq_len > max_len) { seq_len = max_len; }
  if(seq_len < (end - start + 1)) { seq_len = (end - start + 1); }

  _sequence_start = start;
  _sequence = _region_chrom->get_subsequence(_sequence_start, _sequence_start + seq_len, "+");

  if(_sequence.empty()) { return false; }

  //fprintf(stderr, "get genome seq %s  %ld for %ld bp, ret %ld bp\n", _region_chrom->chrom_name().c_str(), _sequence_start, seq_len, _sequence.length());
  //fprintf(stderr, "%s\n", _sequence.c_str());
  return true;
}

