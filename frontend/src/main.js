document.addEventListener('DOMContentLoaded', () => {
    const dropZone = document.getElementById('drop-zone');
    const reportContainer = document.getElementById('forensic-report');
    const tamperList = document.getElementById('tamper-list');

    // Handle Drag & Drop
    dropZone.addEventListener('dragover', (e) => {
        e.preventDefault();
        dropZone.style.borderColor = 'var(--primary)';
    });

    dropZone.addEventListener('dragleave', () => {
        dropZone.style.borderColor = 'var(--glass-border)';
    });

    dropZone.addEventListener('drop', (e) => {
        e.preventDefault();
        const files = e.dataTransfer.files;
        if (files.length > 0) {
            handleVerification(files[0]);
        }
    });

    // Simulate Forensic Verification
    function handleVerification(file) {
        console.log(`Analyzing: ${file.name}`);
        
        // Show loading state (Optional)
        dropZone.innerHTML = `<h3>🔍 Analyzing ${file.name}...</h3>`;

        setTimeout(() => {
            // Mocking a Tampered Result for Scenario #2 (Marks Card Modification)
            showReport({
                isAuthentic: false,
                riskScore: 92,
                tamperedFields: ['CGPA / Marks', 'Digital Signature Mismatch'],
                syncStatus: 'LEDGER MISMATCH'
            });
            
            // Restore drop zone
            dropZone.innerHTML = `
                <div class="drop-content">
                    <div class="icon">✅</div>
                    <h3>Analysis Complete</h3>
                    <p>${file.name} Processed</p>
                    <button class="btn-secondary" onclick="location.reload()">Verify Another</button>
                </div>
            `;
        }, 2000);
    }

    function showReport(data) {
        reportContainer.classList.remove('hidden');
        
        const statusVal = document.getElementById('status-val');
        const syncVal = document.getElementById('sync-val');
        const riskBadge = document.getElementById('risk-badge');

        if (!data.isAuthentic) {
            statusVal.innerText = 'TAMPERED';
            statusVal.className = 'status-fail';
            syncVal.innerText = data.syncStatus;
            riskBadge.innerText = `High Risk: ${data.riskScore}%`;
            riskBadge.style.background = 'var(--danger)';
        }

        // Clear and populate tamper list
        tamperList.innerHTML = '';
        data.tamperedFields.forEach(field => {
            const li = document.createElement('li');
            li.innerHTML = `<span>⚠️</span> ${field}`;
            li.style.color = 'var(--danger)';
            li.style.marginBottom = '0.5rem';
            li.style.listStyle = 'none';
            tamperList.appendChild(li);
        });
        
        // Scroll to report
        reportContainer.scrollIntoView({ behavior: 'smooth' });
    }
});
