/////////////////////////////////////////////////////////////////////
// Low-latency audio input/output streaming
//    * requires HTTPS for client device access
//    * uses websockets for remote transport
//    * uses audio worklets for capture
/////////////////////////////////////////////////////////////////////
var audioContext;       // AudioContext
var audioInputTrack;    // MediaStreamTrack
var audioInputDevice;   // MediaStream
var audioInputStream;   // MediaStreamAudioSourceNode
var audioInputCapture;  // AudioWorkletNode
var audioOutputWorker;  // AudioWorkletNode
var audioOutputMuted = false;

function checkMediaDevices() {
  return (navigator.mediaDevices && 
          navigator.mediaDevices.getUserMedia && 
          navigator.mediaDevices.enumerateDevices);
}

function enumerateAudioDevices() {
	var selectInput = document.getElementById('audio-input-select');
	var selectOutput = document.getElementById('audio-output-select');
	
	if( !checkMediaDevices() ) {
		selectInput.add(new Option('use HTTPS to enable browser audio'));
		selectOutput.add(new Option('use HTTPS to enable browser audio'));
		return;
	}
	
	navigator.mediaDevices.getUserMedia({audio: true, video: false}).then((stream) => { // get permission from user
		navigator.mediaDevices.enumerateDevices().then((devices) => {
			stream.getTracks().forEach(track => track.stop()); // close the device opened to get permissions
			devices.forEach((device) => {
				console.log(`Browser media device:  ${device.kind}  label=${device.label}  id=${device.deviceId}`);
				
				if( device.kind == 'audioinput' )
					selectInput.add(new Option(device.label, device.deviceId));
				else if( device.kind == 'audiooutput' )
					selectOutput.add(new Option(device.label, device.deviceId));
			});
			
			if( selectInput.options.length == 0 )
				selectInput.add(new Option('browser has no audio inputs available'));

			if( selectOutput.options.length == 0 )
				selectOutput.add(new Option('browser has no audio outputs available'));
		});
	}).catch(reportError);
}

function openAudioDevices(inputDeviceId, outputDeviceId) {
	if( !checkMediaDevices() ) {
		console.error('getUserMedia() unavailable -- use HTTPS to enable browser audio');
		return;
	}
	
	if( inputDeviceId == undefined )
		inputDeviceId = document.getElementById('audio-input-select').value;
	
	if( outputDeviceId == undefined )
		outputDeviceId = document.getElementById('audio-output-select').value;
	
	const constraints = {
		video: false,
		audio: {
			deviceId: inputDeviceId
		},
	};
	
	navigator.mediaDevices.getUserMedia(constraints).then((stream) => {
		console.log('Opened audio input device %s', inputDeviceId);

    audioInputDevice = stream;
		audioInputTrack = stream.getAudioTracks()[0];
	  audioSettings = audioInputTrack.getSettings();
		audioInputTrack.enabled = false;  // mute the mic by default

		/*options = {
			//mimeType: 'audio/webm; codecs=opus',
			mimeType: 'audio/webm; codecs=pcm',
		}
		
		audioMicRecorder = new MediaRecorder(audioInputDevice, options);
		audioMicRecorder.ondataavailable = onMicAudio;
		audioMicRecorder.start(250);  // capture interval in milliseconds */
		
		options = {
			//'latencyHint': 1.0,
			'sampleRate': audioSettings.sampleRate,
			'sinkId': outputDeviceId,
		};
		
		audioContext = new AudioContext(options);
		audioInputStream = audioContext.createMediaStreamSource(audioInputDevice);
		audioContext.audioWorklet.addModule("/ion/audio.js").then(() => {
			audioInputCapture = new AudioWorkletNode(audioContext, "AudioCaptureProcessor");
			audioOutputWorker = new AudioWorkletNode(audioContext, "AudioOutputProcessor");
			audioInputStream.connect(audioInputCapture).connect(audioOutputWorker).connect(audioContext.destination);
			audioInputCapture.port.onmessage = onAudioInputCapture;
		});
	}).catch(reportError);
}

function onAudioInputCapture(event) {
	if( audioInputTrack.enabled )  // unmuted
		sendWebsocket(event.data, type=MESSAGE_AUDIO);  // event.data is a Uint16Array

  /*msg = event.data;
	
	if( msg['type'] != 'audio' )
		return;
	
	// encode to base64
	var reader = new FileReader();
	reader.readAsDataURL(new Blob([msg['data']]));
	
	reader.onloadend = function () {
		json = JSON.stringify({
				'type': 'audio',
				'size': msg['data'].length * 2,  // 16-bit samples
				'data': reader.result.slice(reader.result.indexOf(',') + 1), // remove the `data:...;base64,` header
				'settings': audioInputTrack.getSettings(),
			});
		websocket.send(json);
	};*/
}

function onAudioOutput(samples) {
	if( audioOutputWorker != undefined && !audioOutputMuted ) {
		int16Array = new Int16Array(samples);
		audioOutputWorker.port.postMessage(int16Array, [int16Array.buffer]);
	}
}

function onMicAudio(event) {  // used with MediaRecorder
	// encode to base64
	var reader = new FileReader();
	reader.readAsDataURL(event.data);
	
	reader.onloadend = function () {
		json = JSON.stringify({
				'type': 'audio',
				'size': event.data.size,
				'mime': event.data.type,
				'data': reader.result.slice(reader.result.indexOf(',') + 1), // remove the `data:...;base64,` header
			});
		websocket.send(json);
	};
}

function muteAudioInput() {  
	var button = document.getElementById('audio-input-mute');
	const muted = button.classList.contains('bi-mic-fill');
	console.log(`muteAudioInput(${muted})`);
	if( muted )
		button.classList.replace('bi-mic-fill', 'bi-mic-mute-fill');
	else
		button.classList.replace('bi-mic-mute-fill', 'bi-mic-fill');
	if( audioInputTrack != undefined )
		audioInputTrack.enabled = !muted;
}

function muteAudioOutput() {  
	var button = document.getElementById('audio-output-mute');
	const muted = button.classList.contains('bi-volume-up-fill');
	console.log(`muteAudioOutput(${muted})`);
	if( muted )
		button.classList.replace('bi-volume-up-fill', 'bi-volume-mute-fill');
	else
		button.classList.replace('bi-volume-mute-fill', 'bi-volume-up-fill');
	audioOutputMuted = muted;
}

/**
 * Audio relay plugin for live input source capture, with streaming over websocket transport.
 * Relevant resources for development & debugging of audio worklets:
 * 
 *	https://web.dev/patterns/media/microphone-process/
 *	https://gist.github.com/flpvsk/047140b31c968001dc563998f7440cc1
 *  https://stackoverflow.com/questions/5408406/web-workers-without-a-separate-javascript-file
 *	https://stackoverflow.com/questions/57583266/audioworklet-set-output-to-float32array-to-stream-live-audio
 *	https://github.com/GoogleChromeLabs/web-audio-samples/tree/main/src/audio-worklet/design-pattern/wasm-ring-buffer
 */
class AudioCaptureProcessor extends AudioWorkletProcessor {
  process([inputs], [outputs], parameters) {
		// convert float->int16 samples
		var input = inputs[0]; 
		var samples = new Int16Array(input.length);

		for( let i=0; i < input.length; i++ )
			samples[i] = 32767 * Math.min(Math.max(input[i], -1), 1);
		
		this.port.postMessage(samples, [samples.buffer]);
		
		// relay outputs
		//for( let i=0; i < inputs.length && i < outputs.length; i++ )
		//	outputs[i].set(inputs[i]);
		
    return true;
  }
}

/**
 * Audio relay plugin for generating output waveform from incoming websocket stream.
 * @note this is currently configured for receiving 16-bit signed PCM audio buffers. 
 */
class AudioOutputProcessor extends AudioWorkletProcessor {
	constructor(options) {
		super();

		this.queue = [];
		this.playhead = 0;

		this.port.onmessage = this.onmessage.bind(this);
	}
	
	onmessage(event) {
		const { data } = event;
		this.queue.push(data);
	}
	
	process([inputs], [outputs], parameters) {
		const output = outputs[0];
		var samplesWritten = 0;
		
		/*for(let i = 0; i < output.length; i++) {
				output[i] = Math.sin(this.sampleCount * (Math.sin(this.sampleCount/24000.0) + 440.0) * Math.PI * 2.0 / 48000.0); //* 32767;
				this.sampleCount++;
		}*/

		while( this.queue.length > 0 && samplesWritten < output.length ) {
			for( let i=samplesWritten; i < output.length && this.playhead < this.queue[0].length; i++ ) {
				output[i] = this.queue[0][this.playhead] / 32767.0;
				this.playhead++;
				samplesWritten++;
			}
			
			if( this.playhead >= this.queue[0].length ) {
				this.queue.shift();
				this.playhead = 0;
			}
		}

		/*if( samplesWritten < output.length ) {
			console.warn(`gap in output audio  (${samplesWritten} of ${output.length} samples written)`);
		}*/
		
		for( let i=samplesWritten; i < output.length; i++ ) {
			output[i] = 0;
		}
		
		for( let i=1; i < outputs.length; i++ )
			outputs[i].set(outputs[0]);
		
    return true;
  }
}

if( !this.document ) {
  registerProcessor("AudioCaptureProcessor", AudioCaptureProcessor);
  registerProcessor("AudioOutputProcessor", AudioOutputProcessor);
}