## ⚡ Why Eclipse?
Most modern screen dimming utilities (like Pangobright or Electron-based tools) suffer from three fatal flaws for power-users:
1. They eat excessive amounts of background RAM.
2. They constantly poll your CPU loops, draining laptop batteries.
3. They use basic Alpha-Overlay windows, which means they **fail** to dim secure system windows like the Task Manager, UAC Prompts, and the Mouse Cursor due to Windows User Interface Privilege Isolation (UIPI) restrictions.

**Eclipse was engineered from scratch to solve all three.** 

Built exclusively in native Win32 C++ with zero external libraries or installation requirements, Eclipse is arguably the leanest, most aggressive screen dimming utility available for Windows today. 

### 🚀 Key Optimizations & Features
- **Strict 1MB RAM Footprint:** The application actively purges its working set and drops idle memory to an unheard-of ~0.5MB to 1.0MB.
- **0.0% CPU Overhead:** By utilizing static transparent window caching and message-only event loops, Eclipse requires literally zero CPU cycles while idling in the background. 
- **The Hybrid Dimming Engine:** Eclipse utilizes a custom dual-engine approach to bypass Windows security bands.
  - **100% down to 50%:** Eclipse directly manipulates your graphics card's hardware Look-Up-Table (LUT) via SetDeviceGammaRamp. Because the dimming happens *safely* at the GPU level, it universally dims **everything**—including Task Manager, the Action Center, and your cursor.
  - **49% down to 10%:** To prevent triggering Kernel limits on Gamma modification, Eclipse seamlessly falls back to heavily optimized Alpha-Blended Overlays for extreme low-light environments.
- **Micro-Binary:** We stripped all C++ exceptions, aggressively garbage-collected linker sections, and compressed the icon padding to produce a final binary sitting near 60KB.
- **Fully Portable:** No registry keys, no installers, no bloatware. Just a single executable.

---

## 📥 Installation & Usage
1. Go to the **Releases** page on this repository.
2. Download the `Eclipse ` executable release.
3. Run the executable. It will sit silently in your System Tray.

### Controls
Simply **Right-Click** the Eclipse icon in your System Tray to reveal the brightness slider, ranging from 100% down to 10%. 

---

## 🛠️ Technical Specifications
* **Language:** Pure C++
* **Compiler:** MinGW (g++)
* **API:** Native Win32 API 
* **Size:** < 100 KB
* **Compatibility:** Windows 10 / 11

*Built for users who care about what's running on their machines.*
