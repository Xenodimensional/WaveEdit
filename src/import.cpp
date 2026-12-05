#include "WaveEdit.hpp"

#define IMGUI_DEFINE_MATH_OPERATORS
#include "imgui.h"
#include "imgui_internal.h"

#include <libgen.h>
#include <memory>
#include <algorithm>
#include <sstream>
#include "osdialog/osdialog.h"



enum ImportMode {
	CLEAR_IMPORT,
	OVERWRITE_IMPORT,
	ADD_IMPORT,
	MULTIPLY_IMPORT,
};

static float gain;
static float offset;
static float zoom;
static float leftTrim;
static float rightTrim;
static ImportMode mode;
static float *audio = NULL;
static int audioLen;
static std::vector<std::string> sourceFiles;
static float *audioPreview = NULL;
static char status[1024] = "";
static Bank importBank;

const int audioLenMin = 32;
const int audioLenMax = BANK_LEN * MAX_WAVE_LEN * 100;


static void zoomFit() {
	zoom = clampf((float)audioLen / (BANK_LEN * currentBank.waveLength), 0.0002, 800.0);
}

static void clearImport() {
	gain = 0.0;
	offset = 0.0;
	zoom = 1.0;
	leftTrim = 0.0;
	rightTrim = BANK_LEN;
	mode = CLEAR_IMPORT;
	if (audio)
		delete[] audio;
	audio = NULL;
	audioLen = 0;
	if (audioPreview)
		delete[] audioPreview;
	audioPreview = NULL;

	status[0] = '\0';
	sourceFiles.clear();
	importBank.clear();
}

// Preserve sample order, not wall-clock duration: wavetable files are sample data.
static void resampleImport(const float* in,int inLen,float* out,int outLen,double ratio) {
	if(inLen<=0 || outLen<=0) return;
	if(ratio>=1.0/256 && ratio<=256.0) { resample(in,inLen,out,outLen,ratio); return; }
	// Extreme ratios (very short waves / huge sources) use bounded interpolation.
	for(int i=0;i<outLen;++i) {
		double pos=std::max(0.0,std::min(double(inLen-1),i/ratio));
		int left=int(pos), right=mini(left+1,inLen-1);
		out[i]=crossf(in[left],in[right],float(pos-left));
	}
}
static bool loadImportFiles(const std::vector<std::string>& paths,bool append) {
	std::vector<float> combined;
	std::vector<std::string> names;
	if(append && audio) {combined.assign(audio,audio+audioLen); names=sourceFiles;}
	for(const auto& path:paths) {
		if(combined.size()>=size_t(audioLenMax)) {snprintf(status,sizeof(status),"Combined sample limit reached");return false;}
		int length=0; std::unique_ptr<float[]> input(loadAudio(path.c_str(),&length,int(size_t(audioLenMax)-combined.size())));
		if(!input || length<=0 || size_t(length)>size_t(audioLenMax)-combined.size()) {
			snprintf(status,sizeof(status),"Cannot add file or sample limit exceeded: %.800s",path.c_str());
			return false;
		}
		combined.insert(combined.end(),input.get(),input.get()+length);
		names.push_back(path);
	}
	if(combined.size()<audioLenMin) {snprintf(status,sizeof(status),"Combined audio needs at least %d samples",audioLenMin);return false;}
	std::unique_ptr<float[]> next(new float[combined.size()]);
	std::copy(combined.begin(),combined.end(),next.get());
	clearImport();
	audioLen=int(combined.size()); audio=next.release(); sourceFiles.swap(names);
	if(!paths.empty()) uiRememberImportPath(paths.back().c_str());
	zoomFit();
	snprintf(status,sizeof(status),"%d file(s): %d samples",int(sourceFiles.size()),audioLen);
	int count=BANK_LEN*currentBank.waveLength;
	audioPreview=new float[count]();
	resampleImport(audio,audioLen,audioPreview,count,count/double(audioLen));
	return true;
}
static void loadImport(const char* path,bool append=false) {
	loadImportFiles(std::vector<std::string>{path},append);
}

static float getAudioAmplitude() {
	float max = 0.0;
	for (int i = 0; i < audioLen; i++) {
		float amplitude = fabsf(audio[i]);
		if (amplitude > max)
			max = amplitude;
	}
	return max;
}

static void computeImport(float *samples) {
	int waveLength = currentBank.waveLength;
	int bankSampleCount = BANK_LEN * waveLength;
	if (!audio) {
		currentBank.getPostSamples(samples);
		return;
	}

	std::vector<float> importSamples(bankSampleCount);

	// A bunch of weird constants to align the resampler correctly
	// Basically x's and w's are indices for the audio array, y's are for the bank array
	float wl = offset * audioLen;
	float wr = wl + bankSampleCount * zoom;
	float xl = clampf(wl, 0, audioLen);
	float xr = clampf(wr, 0, audioLen);
	float yl = rescalef(xl, wl, wr, 0, bankSampleCount);
	float yr = rescalef(xr, wl, wr, 0, bankSampleCount);
	yl = clampf(yl, 0, bankSampleCount);
	yr = clampf(yr, 0, bankSampleCount);
	yl = clampf(yl, leftTrim * waveLength, rightTrim * waveLength);
	yr = clampf(yr, leftTrim * waveLength, rightTrim * waveLength);
	xl = rescalef(yl, 0, bankSampleCount, wl, wr);
	xr = rescalef(yr, 0, bankSampleCount, wl, wr);
	int xli = roundf(xl);
	int xri = roundf(xr);
	int yli = roundf(yl);
	int yri = roundf(yr);
	double ratio = 1.0 / zoom;

	// Guard crossed trims, out-of-range offsets and empty source regions.
	xli=clampi(xli,0,audioLen); xri=clampi(xri,0,audioLen);
	yli=clampi(yli,0,bankSampleCount); yri=clampi(yri,0,bankSampleCount);
	if(xri>xli && yri>yli) resampleImport(audio+xli,xri-xli,importSamples.data()+yli,yri-yli,ratio);

	// Apply mode mixing and gain
	switch (mode) {
		case CLEAR_IMPORT:
			break;
		case OVERWRITE_IMPORT:
		case ADD_IMPORT:
		case MULTIPLY_IMPORT:
			currentBank.getPostSamples(samples);
			break;
	}

	float amp = powf(10.0, gain / 20.0);
	for (int i = 0; i < bankSampleCount; i++) {
		importSamples[i] *= amp;

		switch (mode) {
			case CLEAR_IMPORT:
				samples[i] = importSamples[i];
				break;
			case OVERWRITE_IMPORT:
				if (yli <= i && i < yri)
					samples[i] = importSamples[i];
				break;
			case ADD_IMPORT:
				samples[i] += importSamples[i];
				break;
			case MULTIPLY_IMPORT:
				samples[i] *= importSamples[i];
				break;
		}
	}
}


void importDroppedFiles(const std::vector<std::string>& paths) {
	if(importBank.waveLength != currentBank.waveLength) {
		importBank.waveLength=currentBank.waveLength;
		clearImport();
	}
	loadImportFiles(paths,false);
}

void importPage() {
	if (importBank.waveLength != currentBank.waveLength) {
		importBank.waveLength = currentBank.waveLength;
		importBank.clear();
		clearImport();
	}
	int bankSampleCount = BANK_LEN * currentBank.waveLength;
	ImGui::BeginChild("Import", ImVec2(0, 0), true);
	{
		ImGui::PushItemWidth(-1.0);

		if (ImGui::Button("Browse...")) {
			char *dir = uiImportDir();
			char *path = osdialog_file(OSDIALOG_OPEN, dir, NULL, NULL);
			free(dir);
			if (path) {
				loadImport(path);
				free(path);
			}
		}
		ImGui::SameLine();
		if(ImGui::Button("Append WAV...")) {
			char* dir=uiImportDir();
			char* path=osdialog_file(OSDIALOG_OPEN,dir,NULL,NULL);
			free(dir);
			if(path){loadImport(path,true);free(path);}
		}
		ImGui::SameLine();
		if(ImGui::Button("Batch paths...")) ImGui::OpenPopup("Import multiple WAVs");
		if(ImGui::BeginPopup("Import multiple WAVs")) {
			static char paths[32768]={};
			ImGui::TextUnformatted("Paste full file paths, one per line, in playback order.");
			ImGui::InputTextMultiline("##paths",paths,sizeof(paths),ImVec2(450,160));
			bool replaceAll=ImGui::Button("Replace with list");
			ImGui::SameLine(); bool append=ImGui::Button("Append list");
			if(replaceAll || append) {
				std::istringstream lines(paths); std::string line; std::vector<std::string> list;
				while(std::getline(lines,line)) {
					if(!line.empty() && line.back()=='\r')line.pop_back();
					if(line.size()>1 && line.front()=='"' && line.back()=='"')line=line.substr(1,line.size()-2);
					if(!line.empty())list.push_back(line);
				}
				if(!list.empty() && loadImportFiles(list,append)) {paths[0]=0;ImGui::CloseCurrentPopup();}
			}
			ImGui::TextWrapped("%s",status);
			ImGui::EndPopup();
		}
		ImGui::Text("%s", status);
		if(!sourceFiles.empty() && ImGui::TreeNode("Source files (in order)")) {
			for(size_t i=0;i<sourceFiles.size();++i) ImGui::Text("%d. %s",int(i+1),sourceFiles[i].c_str());
			ImGui::TreePop();
		}

		playingBank = &importBank;
		float amp = powf(10.0, gain / 20.0);

		// Audio preview
		ImGui::Text("Imported Audio Preview");
		if (audioPreview) {
			std::vector<float> audioPreviewGain(bankSampleCount);
			for (int i = 0; i < bankSampleCount; i++) {
				audioPreviewGain[i] = amp * audioPreview[i];
			}
			float previewStart = offset * bankSampleCount;
			float previewRatio = bankSampleCount / (float)audioLen;
			float previewEnd = previewStart + bankSampleCount * previewRatio * zoom;
			float deltaAudio = renderBankWave("audio preview", 200.0, audioPreviewGain.data(),
				bankSampleCount,
				previewStart,
				previewEnd,
				BANK_LEN);
			offset += deltaAudio;
		}
		else {
			renderBankWave("audio preview", 200.0, NULL,
				bankSampleCount,
				0,
				bankSampleCount,
				BANK_LEN);
		}

		// Bank preview
		ImGui::Text("Bank Preview");
		// Initialize from previous bank
		std::vector<float> bankSamples(bankSampleCount);
		computeImport(bankSamples.data());
		importBank.setSamples(bankSamples.data());
		float deltaBank = renderBankWave("bank preview", 200.0, bankSamples.data(),
			bankSampleCount,
			0,
			bankSampleCount,
			BANK_LEN);
		if(audioLen>0) offset -= deltaBank * zoom / audioLen * bankSampleCount;

		if (audio) {
			ImGui::Text("Import Settings");
			// Gain
			if (ImGui::Button("Reset Gain")) gain = 0.0;
			ImGui::SameLine();
			if (ImGui::Button("Normalize")) {
				gain = clampf(-20.0 * log10f(getAudioAmplitude()), -40.0, 40.0);
			}
			ImGui::SameLine();
			ImGui::PushFont(fontMono);
			ImGui::SliderFloat("##gain", &gain, -40.0, 40.0, "Gain: %.2fdB");
			ImGui::PopFont();

			// Offset
			ImGui::PushFont(fontMono);
			ImGui::SliderFloat("##offset", &offset, 0.0, 1.0, "Offset: %.4f");
			ImGui::PopFont();

			// Zoom
			if (ImGui::Button("Zoom 1:1")) zoom = 1.0;
			ImGui::SameLine();
			if (ImGui::Button("Zoom Fit")) {
				zoomFit();
			}
			static bool snapZoom = false;
			ImGui::SameLine();
			ImGui::Checkbox("Snap to Power of 2", &snapZoom);
			ImGui::SameLine();
			ImGui::PushFont(fontMono);
			ImGui::SliderFloat("##zoom", &zoom, 0.0002, 800.0, "Zoom: %.4f", ImGuiSliderFlags_Logarithmic);
			ImGui::PopFont();
			if (snapZoom) {
				zoom = clampf(powf(2.0, roundf(log2f(zoom))),0.0002f,800.f);
			}

			// Trim
			if (ImGui::Button("Reset Trim")) {
				leftTrim = 0;
				rightTrim = BANK_LEN;
			}
			ImGui::SameLine();
			static bool snapTrim = true;
			ImGui::Checkbox("Snap Trim", &snapTrim);
			if (snapTrim) {
				leftTrim = roundf(leftTrim);
				rightTrim = roundf(rightTrim);
			}
			ImGui::SameLine();
			ImGui::PushItemWidth(-1.0);
			float width = ImGui::CalcItemWidth() / 2.0 - ImGui::GetStyle().FramePadding.y;
			ImGui::PushItemWidth(width);
			ImGui::PushFont(fontMono);
			ImGui::SliderFloat("##leftTrim", &leftTrim, 0.0, BANK_LEN, snapTrim ? "Left Trim: %.0f" : "Left Trim: %.2f");
			ImGui::PopFont();
			ImGui::SameLine();
			ImGui::PushFont(fontMono);
			ImGui::SliderFloat("##rightTrim", &rightTrim, 0.0, BANK_LEN, snapTrim ? "Right Trim: %.0f" : "Right Trim: %.2f");
			ImGui::PopFont();
			ImGui::PopItemWidth();
			ImGui::PopItemWidth();

			// Modes
			if (ImGui::RadioButton("Replace All", mode == CLEAR_IMPORT)) mode = CLEAR_IMPORT;
			ImGui::SameLine();
			if (ImGui::RadioButton("Replace Partial", mode == OVERWRITE_IMPORT)) mode = OVERWRITE_IMPORT;
			ImGui::SameLine();
			if (ImGui::RadioButton("Mix", mode == ADD_IMPORT)) mode = ADD_IMPORT;
			ImGui::SameLine();
			if (ImGui::RadioButton("Ring Modulate", mode == MULTIPLY_IMPORT)) mode = MULTIPLY_IMPORT;

			// Apply
			if (ImGui::Button("Cancel")) {
				clearImport();
			}
			ImGui::SameLine();
			if (ImGui::Button("Import")) {
				currentBank = importBank;
				historyPushDiscrete();
				clearImport();
			}
		}
	}
	ImGui::EndChild();
}
